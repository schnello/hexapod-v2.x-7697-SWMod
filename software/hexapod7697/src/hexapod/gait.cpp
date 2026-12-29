#include "gait.h"
#include "config.h"
#include "math_util.h"

#include <cmath>

using namespace hexapod::config;

namespace hexapod {

    namespace {
        //
        // Gait parameters
        //
        //   duty:     part of the cycle a leg stands on the ground
        //   spacing:  phase between neighboring legs on one side
        //             (wave from the rear leg to the front leg)
        //   left:     phase of the left rear leg (right rear leg = 0)
        //   stanceMax: longest stance (slowest stepping) in s
        //
        // Legs swinging together:
        //   wave:     one leg after the other: RR, R, FR, RL, L, FL
        //   tetrapod: {RR, FL}, {R, RL}, {FR, L}
        //   tripod:   {FR, RR, L}, {R, RL, FL}
        //
        struct GaitParams {
            float duty;
            float spacing;
            float left;
            float stanceMax;
        };

        const GaitParams kParams[Gait::TYPE_COUNT] = {
            { 5.0f / 6, 1.0f / 6, 0.5f,     2.0f },  // WAVE, short steps: less load on the middle legs sideways
            { 2.0f / 3, 1.0f / 3, 1.0f / 3, 1.5f },  // TETRAPOD
            { 0.5f,     0.5f,     0.5f,     1.0f },  // TRIPOD
        };

        // switch to the next faster gait above this part of its capacity,
        // back to the slower one below this part of the slower one's capacity
        const float kUpshift = 0.9f;
        const float kDownshift = 0.75f;

        // shortest stance of a gait: the swing must not get faster than
        // kGaitSwingTimeMin (servo speed)
        float stanceMin(int type) {
            const float d = kParams[type].duty;
            return kGaitSwingTimeMin * d / (1 - d);
        }

        // legs in the air at the same time (wave 1, tetrapod 2, tripod 3)
        int maxSwinging(int type) {
            return (int)(kLegCount * (1 - kParams[type].duty) + 0.5f);
        }

        // fastest gait in use
        const Gait::Type kFastestGait = kGaitTripod ? Gait::TRIPOD : Gait::TETRAPOD;

        // phase where the swing of a leg starts (leg index see LegIndex)
        float legOffset(int type, int leg) {
            const GaitParams& p = kParams[type];
            float o = 0;
            switch (leg) {
            case LEG_REAR_RIGHT:  o = 0; break;
            case LEG_RIGHT:       o = p.spacing; break;
            case LEG_FRONT_RIGHT: o = 2 * p.spacing; break;
            case LEG_REAR_LEFT:   o = p.left; break;
            case LEG_LEFT:        o = p.left + p.spacing; break;
            case LEG_FRONT_LEFT:  o = p.left + 2 * p.spacing; break;
            }
            return o - std::floor(o);
        }

        // legs next to each other on one side, and opposite legs
        const int kNeighbors[kLegCount][3] = {
            { 1, 5, -1 },   // FR: R, FL
            { 0, 2, 4 },    // R: FR, RR, L
            { 1, 3, -1 },   // RR: R, RL
            { 4, 2, -1 },   // RL: L, RR
            { 3, 5, 1 },    // L: RL, FL, R
            { 4, 0, -1 },   // FL: L, FR
        };

        // horizontal progress of a swing: the foot lifts first (10%), moves
        // with smooth start/stop and is set down vertically (last 10%)
        float swingShape(float u) {
            return smoothstep((u - 0.1f) / 0.8f);
        }

        // limit horizontal distance of p from n to maxDist
        void clampHorizontal(Point3D& p, const Point3D& n, float maxDist) {
            float dx = p.x_ - n.x_;
            float dy = p.y_ - n.y_;
            float d = std::sqrt(dx * dx + dy * dy);
            if (d > maxDist) {
                float k = maxDist / d;
                p.x_ = n.x_ + dx * k;
                p.y_ = n.y_ + dy * k;
            }
        }

        // outward direction of each leg (see Leg::kMounts), as unit vector
        const float kOutX[kLegCount] = { 0.7071f, 1.0f, 0.7071f, -0.7071f, -1.0f, -0.7071f };
        const float kOutY[kLegCount] = { 0.7071f, 0.0f, -0.7071f, -0.7071f, 0.0f, 0.7071f };

        // How far a foot can move from its neutral position (mm, any
        // direction) for the body heights kHeightMin, kHeightMin + 5 mm, ...
        // Computed from the leg kinematics and joint limits (1 degree margin),
        // so that the foot can still be lifted by 8 mm everywhere.
        const float kReach[] = { 26.0f, 36.0f, 48.0f, 46.0f, 43.0f, 39.0f, 35.0f, 30.0f };
        const float kReachStep = 5.0f;
        const int kReachCount = sizeof(kReach) / sizeof(kReach[0]);

        float reachLimit(float height) {
            const float idx = clamp((height - kHeightMin) / kReachStep, 0, kReachCount - 1);
            int i = (int)idx;
            if (i > kReachCount - 2)
                i = kReachCount - 2;
            const float r = kReach[i] + (kReach[i + 1] - kReach[i]) * (idx - i);
            return r < kGaitReachMax ? r : kGaitReachMax;
        }

        // Highest foot position (mm, relative to the joints) at a horizontal
        // distance r from joint 1: up to the thigh limit (75 degree) and the
        // foot limit (-60 degree), 1 degree margin each.
        const float kThighMax = 74 * kPi / 180;
        const float kKneeMin = (90 - 59) * kPi / 180;       // angle between thigh and foot
        const float kKneeX = kLegJoint1ToJoint2 + kLegJoint2ToJoint3 * std::cos(kThighMax);
        const float kKneeZ = kLegJoint2ToJoint3 * std::sin(kThighMax);
        const float kTipDistMin2 = kLegJoint2ToJoint3 * kLegJoint2ToJoint3 + kLegJoint3ToTip * kLegJoint3ToTip
            - 2 * kLegJoint2ToJoint3 * kLegJoint3ToTip * std::cos(kKneeMin);    // joint 2 to tip, squared

        float maxFootZ(float r) {
            const float dx = r - kKneeX;
            const float h2 = kLegJoint3ToTip * kLegJoint3ToTip - dx * dx;
            float z = kKneeZ - (h2 > 0 ? std::sqrt(h2) : 0);
            const float x = r - kLegJoint1ToJoint2;
            const float v2 = kTipDistMin2 - x * x;
            if (v2 > 0 && z > -std::sqrt(v2))
                z = -std::sqrt(v2);
            return z;
        }
    }

    void Gait::setHeight(float height) {
        height_ = height;
        reach_ = reachLimit(height);
        halfStride_ = kGaitHalfStrideMax * reach_ / kGaitReachMax;
    }

    bool Gait::heightPossible(float height) const {
        const float r = reachLimit(height);
        if (r >= reach_)
            return true;
        for (int i = 0; i < kLegCount; i++) {
            const Vec2 d = footOffset(i);
            if (d.x * d.x + d.y * d.y > r * r)
                return false;
        }
        return true;
    }

    void Gait::start(const Locations& neutral) {
        neutral_ = neutral;
        feet_ = neutral;
        target_ = Twist();
        current_ = Twist();
        idle_ = true;
    }

    void Gait::setCommand(const WalkCommand& cmd) {
        Twist t;
        t.vx = clamp(cmd.strafe, -1, 1) * kGaitMaxSpeed;
        t.vy = clamp(cmd.forward, -1, 1) * kGaitMaxSpeed;
        t.w = clamp(cmd.turn, -1, 1) * kGaitMaxTurn;

        // scale the whole command down if a leg would need a longer stride
        // than possible. Scaling all components together keeps the curve
        // radius, so curves stay the same, only slower.
        const float limit = capacity(kFastestGait);
        const float s = footSpeedMax(t);
        if (s > limit) {
            const float k = limit / s;
            t.vx *= k;
            t.vy *= k;
            t.w *= k;
        }
        target_ = t;
    }

    void Gait::update(int elapsed) {
        if (elapsed <= 0)
            return;

        if (idle_) {
            if (target_.isZero())
                return;
            beginWalking();
        }

        const float dt = elapsed / 1000.0f;

        rampTwist(dt);
        selectType();
        advanceCycle(dt);
        moveStanceLegs(dt);
        moveSwingLegs(dt);
        markOverdueLegs();
        startPendingSwings();
        finishWalking();
    }

    //
    // The parts of update()
    //

    // begin with the slow gait, it shifts up while the speed ramps up
    void Gait::beginWalking() {
        idle_ = false;
        type_ = WAVE;
        phase_ = 0;
        for (int i = 0; i < kLegCount; i++) {
            legs_[i] = LegState();
            legs_[i].stanceElapsed = 1000;
            legs_[i].due = inWindow(i);
        }
    }

    void Gait::rampTwist(float dt) {
        current_.vx = approach(current_.vx, target_.vx, kGaitAccel * dt);
        current_.vy = approach(current_.vy, target_.vy, kGaitAccel * dt);
        current_.w = approach(current_.w, target_.w, kGaitTurnAccel * dt);
    }

    // The gait depends on the speed (with hysteresis), slow: wave, medium:
    // tetrapod, fast: tripod if enabled. When stopping keep the gait so the
    // feet are put back quickly.
    void Gait::selectType() {
        const float speed = footSpeedMax(current_);
        int t = type_;
        if (!target_.isZero()) {
            while (t < kFastestGait && speed > kUpshift * capacity(t))
                t++;
            while (t > WAVE && speed < kDownshift * capacity(t - 1))
                t--;
        }
        const bool changed = t != type_;
        type_ = static_cast<Type>(t);
        stanceTime_ = stanceTime(speed);
        if (changed)
            rephase();
    }

    // a leg is due when its swing window begins
    void Gait::advanceCycle(float dt) {
        const float cycle = stanceTime_ / kParams[type_].duty;

        float before[kLegCount];
        for (int i = 0; i < kLegCount; i++)
            before[i] = windowPos(i);
        phase_ += dt / cycle;
        phase_ -= std::floor(phase_);
        for (int i = 0; i < kLegCount; i++) {
            if (windowPos(i) < before[i])     // wrapped: window start passed
                legs_[i].due = true;
        }
    }

    // stance legs move opposite to the body motion
    void Gait::moveStanceLegs(float dt) {
        const float k = bodySlowdown();
        const float a = -current_.w * dt * k;
        const float c = std::cos(a);
        const float s = std::sin(a);
        for (int i = 0; i < kLegCount; i++) {
            if (legs_[i].swinging)
                continue;
            Point3D& p = feet_.at(i);
            const float x = p.x_ * c - p.y_ * s - current_.vx * dt * k;
            const float y = p.x_ * s + p.y_ * c - current_.vy * dt * k;
            p.x_ = x;
            p.y_ = y;
            p.z_ = neutral_.get(i).z_;
            clampHorizontal(p, neutral_.get(i), reach_);
            legs_[i].stanceElapsed += dt;
        }
    }

    // swing legs: lift, move to the next touchdown point, set down
    void Gait::moveSwingLegs(float dt) {
        const float duty = kParams[type_].duty;
        const float swingTime = stanceTime_ * (1 - duty) / duty;

        for (int i = 0; i < kLegCount; i++) {
            LegState& leg = legs_[i];
            if (!leg.swinging)
                continue;

            leg.swingProgress += dt / swingTime * leg.swingRate;
            const bool finished = leg.swingProgress >= 1;
            const float u = finished ? 1.0f : leg.swingProgress;
            const float f = swingShape(u);

            const Point3D target = swingTarget(i);
            const Point3D& n = neutral_.get(i);
            Point3D& p = feet_.at(i);
            p.x_ = mix(leg.swingStart.x_, target.x_, f);
            p.y_ = mix(leg.swingStart.y_, target.y_, f);

            if (finished) {
                p.z_ = n.z_;
                leg.swinging = false;
                leg.stanceElapsed = 0;
                continue;
            }
            // a lifted foot cannot move far toward the body: lower it there
            const float lift = kGaitLift * std::sin(kPi * u);
            const float limit = liftLimit(i, p);
            p.z_ = n.z_ + (lift < limit ? lift : limit);
        }
    }

    // a stance foot at the end of its stride must step even if its
    // turn in the cycle has not come yet (start, gait change)
    void Gait::markOverdueLegs() {
        for (int i = 0; i < kLegCount; i++) {
            if (legs_[i].swinging)
                continue;
            const Vec2 d = footOffset(i);
            const Vec2 v = footVelocity(i);
            if (d.x * d.x + d.y * d.y >= halfStride_ * halfStride_ && d.x * v.x + d.y * v.y > 0) {
                legs_[i].due = true;
                legs_[i].urgent = true;
            }
        }
    }

    // Start pending swings when the neighbors stand on the ground and not
    // more legs are in the air than the gait allows (wave 1, tetrapod 2,
    // tripod 3). A leg at the end of its stride may step anyway, but never
    // more legs than in the fastest gait in use.
    void Gait::startPendingSwings() {
        int inAir = swingingCount();
        for (int i = 0; i < kLegCount; i++) {
            LegState& leg = legs_[i];
            if (leg.swinging || !leg.due)
                continue;
            if (inAir >= maxSwinging(leg.urgent ? kFastestGait : type_))
                continue;
            if (stopping() && footInPlace(i)) {
                leg.due = false;    // already in place, no step needed
                continue;
            }
            // just set down (e.g. after a gait change): stand a moment first
            if (leg.stanceElapsed < 0.3f * stanceTime_)
                continue;
            if (neighborSwinging(i))
                continue;
            startSwing(i);
            inAir++;
        }
    }

    // stopped with all feet in place?
    void Gait::finishWalking() {
        if (!stopping())
            return;
        for (int i = 0; i < kLegCount; i++) {
            if (legs_[i].swinging || !footInPlace(i))
                return;
        }
        feet_ = neutral_;
        idle_ = true;
    }

    //
    // After a gait change: continue the new gait from where the legs are.
    // For every leg the position within its own step is estimated (swing
    // progress, or how far the foot has travelled through its stance),
    // then the cycle phase of the new gait that fits all legs best is
    // chosen. Legs whose swing window is already open become due.
    //
    void Gait::rephase() {
        const float duty = kParams[type_].duty;
        float legPhase[kLegCount];
        float weight[kLegCount];

        for (int i = 0; i < kLegCount; i++) {
            if (legs_[i].swinging) {
                legPhase[i] = legs_[i].swingProgress * (1 - duty);
                weight[i] = 2.0f;   // a leg in the air must stay in its window
                continue;
            }
            const Vec2 d = footOffset(i);
            const Vec2 v = footVelocity(i);
            const float m = std::sqrt(v.x * v.x + v.y * v.y);
            float progress = 0.5f;
            weight[i] = 0.2f;
            if (m > 1.0f) {
                // stance runs from -half to +half along the foot velocity
                float half = m * stanceTime_ / 2;
                if (half < 5.0f)
                    half = 5.0f;
                const float along = (d.x * v.x + d.y * v.y) / m;
                progress = clamp((along + half) / (2 * half), 0, 1);
                weight[i] = 1.0f;
            }
            legPhase[i] = (1 - duty) + progress * duty;
        }

        // best cycle phase: smallest weighted (circular) distance to the
        // phase each leg suggests
        float best = phase_;
        float bestCost = 1e9f;
        for (int k = 0; k < 120; k++) {
            const float ph = k / 120.0f;
            float cost = 0;
            for (int i = 0; i < kLegCount; i++) {
                float d = ph - (legPhase[i] + legOffset(type_, i));
                d -= std::floor(d);
                if (d > 0.5f)
                    d = 1 - d;
                cost += weight[i] * d * d;
            }
            if (cost < bestCost) {
                bestCost = cost;
                best = ph;
            }
        }
        phase_ = best;

        for (int i = 0; i < kLegCount; i++)
            legs_[i].due = !legs_[i].swinging && inWindow(i);
    }

    void Gait::startSwing(int index) {
        LegState& leg = legs_[index];
        leg.swinging = true;
        leg.swingProgress = 0;
        leg.swingStart = feet_.get(index);
        leg.due = false;
        leg.urgent = false;

        // a swing that starts late within its window ends with the
        // window anyway (at most 30% faster), so delays cannot add up
        leg.swingRate = 1.0f;
        if (inWindow(index)) {
            const float window = 1 - kParams[type_].duty;
            const float remain = (window - windowPos(index)) / window;
            leg.swingRate = 1.0f / (remain > 0.7f ? remain : 0.7f);
        }
    }

    //
    // Limits
    //

    // highest foot speed a gait can walk with full strides
    float Gait::capacity(int type) const {
        return 2 * halfStride_ / stanceMin(type);
    }

    // highest foot speed over all legs (feet at neutral) for a body twist
    float Gait::footSpeedMax(const Twist& t) const {
        float m = 0;
        for (int i = 0; i < kLegCount; i++) {
            const Point3D& n = neutral_.get(i);
            // velocity of the ground point under the foot relative to the body
            const float fx = t.vx - t.w * n.y_;
            const float fy = t.vy + t.w * n.x_;
            const float v = std::sqrt(fx * fx + fy * fy);
            if (v > m)
                m = v;
        }
        return m;
    }

    // duration of one stance: long, slow steps at low speed; when the
    // stride limit is reached the steps get faster instead of longer
    float Gait::stanceTime(float footSpeed) const {
        const float lo = stanceMin(type_);
        if (footSpeed < 1.0f)
            return lo;      // stopping: put the feet back briskly
        return clamp(2 * halfStride_ / footSpeed, lo, kParams[type_].stanceMax);
    }

    // how far a foot can be lifted at this position
    float Gait::liftLimit(int leg, const Point3D& p) const {
        const Point3D& n = neutral_.get(leg);
        const float x = p.x_ - n.x_ + kOutX[leg] * kStandReach;     // from joint 1
        const float y = p.y_ - n.y_ + kOutY[leg] * kStandReach;
        const float lift = maxFootZ(std::sqrt(x * x + y * y)) - (n.z_ - height_);
        return lift > 0 ? lift : 0;
    }

    // The body cannot be faster than the legs can step: when a stance foot
    // moves beyond its normal stride toward its reach limit, slow the body
    // down (factor 1..0, stop at the limit) until the leg stepped.
    // Happens while speeding up; feet never slip.
    float Gait::bodySlowdown() const {
        float k = 1.0f;
        for (int i = 0; i < kLegCount; i++) {
            if (legs_[i].swinging)
                continue;
            const Vec2 d = footOffset(i);
            const Vec2 v = footVelocity(i);
            const float dist = std::sqrt(d.x * d.x + d.y * d.y);
            if (dist > halfStride_ && d.x * v.x + d.y * v.y > 0) {
                const float ki = clamp((reach_ - dist) / (reach_ - halfStride_), 0, 1);
                if (ki < k)
                    k = ki;
            }
        }
        return k;
    }

    //
    // State of one leg
    //

    Gait::Vec2 Gait::footOffset(int leg) const {
        const Point3D& p = feet_.get(leg);
        const Point3D& n = neutral_.get(leg);
        return Vec2{ p.x_ - n.x_, p.y_ - n.y_ };
    }

    Gait::Vec2 Gait::footVelocity(int leg) const {
        const Point3D& p = feet_.get(leg);
        return Vec2{ -(current_.vx - current_.w * p.y_), -(current_.vy + current_.w * p.x_) };
    }

    bool Gait::footInPlace(int leg) const {
        const Vec2 d = footOffset(leg);
        return std::fabs(d.x) <= 1.0f && std::fabs(d.y) <= 1.0f;
    }

    // touchdown point: ahead of the neutral position by half the distance
    // the foot travels during the next stance, so the stance is centered
    // around the neutral position (also for curves)
    Point3D Gait::swingTarget(int leg) const {
        const Point3D& n = neutral_.get(leg);
        const float half = stanceTime_ / 2;
        const float a = current_.w * half;
        const float c = std::cos(a);
        const float s = std::sin(a);
        Point3D p(
            n.x_ * c - n.y_ * s + current_.vx * half,
            n.x_ * s + n.y_ * c + current_.vy * half,
            n.z_);
        clampHorizontal(p, n, halfStride_);
        return p;
    }

    float Gait::windowPos(int leg) const {
        const float d = phase_ - legOffset(type_, leg);
        return d - std::floor(d);
    }

    bool Gait::inWindow(int leg) const {
        return windowPos(leg) < 1 - kParams[type_].duty;
    }

    bool Gait::neighborSwinging(int leg) const {
        for (int n : kNeighbors[leg]) {
            if (n >= 0 && legs_[n].swinging)
                return true;
        }
        return false;
    }

    int Gait::swingingCount() const {
        int count = 0;
        for (const auto& leg : legs_) {
            if (leg.swinging)
                count++;
        }
        return count;
    }

}

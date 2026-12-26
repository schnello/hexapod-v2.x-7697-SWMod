#pragma once

#include "base.h"

namespace hexapod {

    //
    // Walking command, all values normalized to -1..1
    //
    //   forward: + forward,     - backward
    //   strafe:  + to the right, - to the left
    //   turn:    + turn left (counter-clockwise seen from above), - turn right
    //
    struct WalkCommand {
        float forward = 0;
        float strafe = 0;
        float turn = 0;

        bool isZero() const {
            return forward == 0 && strafe == 0 && turn == 0;
        }
    };

    //
    // Insect-like gait computed in real time from a velocity command.
    //
    // Like insects the gait depends on the speed:
    //
    //   slow:    wave gait     - one leg after the other, 5 legs on the ground
    //   medium:  tetrapod gait - two legs at a time, 4 legs on the ground
    //   fast:    tripod gait   - three legs at a time (only if config::kGaitTripod)
    //
    // On each side the steps run as a wave from the rear to the front leg.
    // The slower the gait, the longer a leg stands compared to its swing,
    // so the load is spread over more legs and the body stays level.
    //
    // - Stance feet follow the exact rotation around the momentary turning
    //   center, so curves do not make the feet slip.
    // - More stick first gives longer steps, then faster steps, then the
    //   next faster gait. The step length is limited so every leg stays
    //   within its reach.
    // - A leg only lifts when its neighbors (same side and opposite leg)
    //   stand on the ground. This keeps the hexapod stable also while the
    //   gait changes.
    // - Speed changes are ramped, swings start and end without horizontal
    //   velocity, and on a zero command the feet are put back to the
    //   neutral (standby) position before the gait reports idle().
    //
    class Gait {
    public:
        enum Type {
            WAVE = 0,
            TETRAPOD,
            TRIPOD,
            TYPE_COUNT
        };

        Gait() = default;

        // start walking from the neutral foot positions
        void start(const Locations& neutral);

        void setCommand(const WalkCommand& cmd);

        // Body height relative to standby (mm, + higher). locations() do not
        // contain it, but stride and lift depend on it.
        void setHeight(float height);
        // false: a foot is still too far out for this height, try again later
        bool heightPossible(float height) const;

        // advance by elapsed ms
        void update(int elapsed);

        const Locations& locations() const { return feet_; }

        // true when stopped with all feet at the neutral position
        bool idle() const { return idle_; }

        Type type() const { return type_; }

    private:
        struct Twist {
            float vx = 0;   // mm/s, + right
            float vy = 0;   // mm/s, + forward
            float w = 0;    // rad/s, + counter-clockwise
        };

        void rampTwist(float dt);
        float footSpeedMax(const Twist& t) const;
        float capacity(int type) const;
        float liftLimit(int leg, const Point3D& p) const;
        Type selectType(float footSpeed) const;
        float stanceTime(float footSpeed) const;
        Point3D swingTarget(int leg, float ts) const;
        float windowPos(int leg) const;     // 0..1 position relative to the swing window start
        void rephase();
        bool neighborSwinging(int leg) const;
        bool targetZero() const;
        bool currentZero() const;

    private:
        Locations neutral_;
        Locations feet_;

        float height_ = 0;          // mm
        float reach_ = 0;           // mm, safety clamp for feet on the ground
        float halfStride_ = 0;      // mm, foot offset from neutral at touchdown

        Twist target_;          // commanded (already limited to leg reach)
        Twist current_;         // ramped

        Type type_ = TRIPOD;
        float phase_ = 0;           // 0..1, position in the gait cycle
        float stanceTime_ = 0.5f;   // s

        bool swinging_[6] = {};
        float swingProgress_[6] = {};   // 0..1
        float stanceElapsed_[6] = {};   // s since touchdown
        bool due_[6] = {};              // swing window reached, swing pending
        bool urgent_[6] = {};           // stance foot at the end of its stride
        float swingRate_[6] = {};       // > 1: late swing, catches up with its window
        Point3D swingStart_[6];

        bool idle_ = true;
    };

}

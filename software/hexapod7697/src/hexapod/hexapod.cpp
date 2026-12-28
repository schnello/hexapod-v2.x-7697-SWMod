#include "hexapod.h"
#include "config.h"
#include "debug.h"
#include "math_util.h"
#include "servo.h"

#include <cmath>

namespace hexapod {

    HexapodClass Hexapod;

    HexapodClass::HexapodClass():
        legs_{{LEG_FRONT_RIGHT}, {LEG_RIGHT}, {LEG_REAR_RIGHT}, {LEG_REAR_LEFT}, {LEG_LEFT}, {LEG_FRONT_LEFT}},
        calibration_{legs_}
    {
    }

    void HexapodClass::init(bool setting) {
        Servo::init();
        calibration_.init();

        // The first movement step sets the standby position, nothing is sent
        // to the servos yet.
        movement_.finishStep();

        // stand up slowly, done by process() (not in setting mode: calibration
        // needs the servos at their test angles)
        if (!setting)
            posture_.standUp();

        LOG_INFO("Hexapod init done.");
    }

    void HexapodClass::toggleRest() {
        if (posture_.wantsUp())
            posture_.lieDown();
        else
            posture_.standUp();
    }

    void HexapodClass::attack() {
        if (standing() && !gesture_.active())
            attackRequested_ = true;
    }

    void HexapodClass::process(MovementMode mode, const WalkCommand& walk, int elapsed) {
        if (posture_.state() != Posture::STANDING) {
            processPosture(elapsed);
            return;
        }
        if (posture_.wantsUp()) {
            processStanding(mode, walk, elapsed);
            return;
        }
        // lie down: first end walking or a pose in the standby position
        attackRequested_ = false;
        processStanding(MOVEMENT_STANDBY, WalkCommand(), elapsed);
        if (inStandby() && !gesture_.active() && height_ == 0 && level())
            processPosture(elapsed);
    }

    void HexapodClass::processPosture(int elapsed) {
        const bool wasOff = posture_.state() == Posture::OFF;
        posture_.update(elapsed);

        if (posture_.state() == Posture::OFF) {
            if (!wasOff) {
                for (auto& leg : legs_)
                    leg.off();
            }
            return;
        }
        for (int i = 0; i < kLegCount; i++) {
            if (posture_.legActive(i))
                legs_[i].moveTipLocal(posture_.tip(i));
        }
    }

    void HexapodClass::processStanding(MovementMode mode, const WalkCommand& walk, int elapsed) {
        // always played to the end, it ends in the standby position
        if (gesture_.active()) {
            processGesture(elapsed);
            return;
        }

        // everything else waits until the body is level again
        updateLook(mode == MOVEMENT_STANDBY && !attackRequested_ && posture_.wantsUp(), elapsed);
        if (attackRequested_ || look_.active || !level())
            mode = MOVEMENT_STANDBY;

        // table movements (poses like rotate / twist) have priority,
        // the stick only walks while no such movement is requested
        const bool wantWalk = mode == MOVEMENT_STANDBY && !walk.isZero() && !attackRequested_
            && !look_.active && level();

        // the poses are made for the standby height, wait until it is reached
        updateHeight(mode != MOVEMENT_STANDBY || attackRequested_ || !posture_.wantsUp(), elapsed);
        if (height_ != 0)
            mode = MOVEMENT_STANDBY;

        if (walking_) {
            // finish walking first: with a zero command the gait puts all
            // feet back to the neutral position and then reports idle
            processWalking(wantWalk ? walk : WalkCommand(), elapsed);
        }
        else if (attackRequested_ && inStandby() && height_ == 0 && level()) {
            attackRequested_ = false;
            gesture_.start();
        }
        else if (wantWalk && inStandby()) {
            // standby position == neutral position of the gait
            gait_.start(standbyLocations());
            processWalking(walk, elapsed);
        }
        else {
            // table based movement (also used to go back to standby before
            // walking starts, e.g. after a pose)
            if (movement_.mode() != mode)
                movement_.setMode(mode);
            moveLegs(movement_.next(elapsed));
        }
    }

    void HexapodClass::processWalking(const WalkCommand& walk, int elapsed) {
        gait_.setCommand(walk);
        gait_.update(elapsed);
        moveLegs(gait_.locations());
        walking_ = !gait_.idle();
    }

    void HexapodClass::processGesture(int elapsed) {
        gesture_.update(elapsed);

        const Point3D shift(0, gesture_.shift(), 0);
        for (int i = 0; i < kLegCount; i++) {
            Point3D foot = standbyLocations().get(i);
            foot += shift;
            const bool front = i == LEG_FRONT_RIGHT || i == LEG_FRONT_LEFT;
            if (front && gesture_.raised() > 0) {
                float angles[kJointCount];
                gesture_.frontAngles(i == LEG_FRONT_RIGHT, angles);
                legs_[i].moveRaised(foot, angles, gesture_.raised());
            }
            else {
                legs_[i].moveTip(foot);
            }
        }
    }

    // normal: go back to the standby height
    void HexapodClass::updateHeight(bool normal, int elapsed) {
        float target = height_;
        if (normal)
            target = 0;
        else if (heightDirection_ && (walking_ || inStandby()))
            target = heightDirection_ > 0 ? config::kHeightMax : config::kHeightMin;

        const float height = approach(height_, target, config::kHeightSpeed * elapsed / 1000);
        if (!walking_ || gait_.heightPossible(height))
            height_ = height;
        gait_.setHeight(height_);
    }

    // allowed: false = back to level
    void HexapodClass::updateLook(bool allowed, int elapsed) {
        float x = 0, y = 0, z = 0;
        if (allowed && look_.active && inStandby()) {
            // less tilt near the lowest and the highest body height
            float tilt = config::kLookTilt;
            if (height_ < 0)
                tilt += 0.4f * height_;
            else if (height_ > 10)
                tilt -= 0.2f * (height_ - 10);

            const float amount = std::sqrt(look_.up * look_.up + look_.lean * look_.lean);
            if (amount > 1)
                tilt /= amount;
            x = tilt * look_.up;
            y = tilt * look_.lean;
            z = -config::kLookTurn * clamp(look_.right, -1, 1);
        }
        const float step = config::kLookSpeed * elapsed / 1000;
        tiltX_ = approach(tiltX_, x, step);
        tiltY_ = approach(tiltY_, y, step);
        turnZ_ = approach(turnZ_, z, step);
    }

    void HexapodClass::moveLegs(const Locations& locations) {
        // body higher = all feet lower
        const Point3D offset(0, 0, height_);
        if (level()) {
            for (int i = 0; i < kLegCount; i++)
                legs_[i].moveTip(locations.get(i) - offset);
            return;
        }

        // Body turned by Rz * Rx * Ry = feet turned back the other way
        const float rad = kPi / 180;
        const float cx = std::cos(tiltX_ * rad), sx = std::sin(tiltX_ * rad);
        const float cy = std::cos(tiltY_ * rad), sy = std::sin(tiltY_ * rad);
        const float cz = std::cos(turnZ_ * rad), sz = std::sin(turnZ_ * rad);
        for (int i = 0; i < kLegCount; i++) {
            const Point3D p = locations.get(i) - offset;
            const float x1 = cz * p.x_ + sz * p.y_;
            const float y1 = cz * p.y_ - sz * p.x_;
            const float y2 = cx * y1 + sx * p.z_;
            const float z2 = cx * p.z_ - sx * y1;
            legs_[i].moveTip(Point3D(cy * x1 - sy * z2, y2, sy * x1 + cy * z2));
        }
    }

}

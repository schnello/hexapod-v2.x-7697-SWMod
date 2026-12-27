#include "hexapod.h"
#include "config.h"
#include "debug.h"
#include "math_util.h"
#include "servo.h"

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
        if (posture_.state() == Posture::STANDING && posture_.wantsUp() && !gesture_.active())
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
        if (inStandby() && !gesture_.active() && height_ == 0)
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

        if (attackRequested_)
            mode = MOVEMENT_STANDBY;

        // table movements (poses like rotate / twist) have priority,
        // the stick only walks while no such movement is requested
        const bool wantWalk = mode == MOVEMENT_STANDBY && !walk.isZero() && !attackRequested_;

        // the poses are made for the standby height, wait until it is reached
        updateHeight(mode != MOVEMENT_STANDBY || attackRequested_ || !posture_.wantsUp(), elapsed);
        if (height_ != 0)
            mode = MOVEMENT_STANDBY;

        if (walking_) {
            // finish walking first: with a zero command the gait puts all
            // feet back to the neutral position and then reports idle
            processWalking(wantWalk ? walk : WalkCommand(), elapsed);
        }
        else if (attackRequested_ && inStandby() && height_ == 0) {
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

    void HexapodClass::moveLegs(const Locations& locations) {
        // body higher = all feet lower
        const Point3D offset(0, 0, height_);
        for (int i = 0; i < kLegCount; i++)
            legs_[i].moveTip(locations.get(i) - offset);
    }

}

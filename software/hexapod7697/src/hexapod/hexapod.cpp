
#include <Arduino.h>

#include "hexapod.h"
#include "servo.h"
#include "debug.h"
#include "config.h"

// TBD: move to hal
#include <LFlash.h>

namespace hexapod {

    HexapodClass Hexapod;

    HexapodClass::HexapodClass(): 
        legs_{{0}, {1}, {2}, {3}, {4}, {5}}, 
        movement_{MOVEMENT_STANDBY},
        mode_{MOVEMENT_STANDBY}
    {

    }

    void HexapodClass::init(bool setting) {
        Servo::init();

        // LFlash.begin() is called in setup()
        calibrationDeleteOld();
#if !SERVO_TEST_ONLY
        calibrationLoad();
#endif

        // The first movement step sets the standby position, nothing is sent
        // to the servos yet.
        movement_.next(0);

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

    void HexapodClass::movePosture(int elapsed) {
        const bool wasOff = posture_.state() == Posture::OFF;
        posture_.update(elapsed);

        if (posture_.state() == Posture::OFF) {
            if (!wasOff) {
                for (int i = 0; i < 6; i++)
                    legs_[i].off();
            }
            return;
        }
        for (int i = 0; i < 6; i++) {
            if (posture_.legActive(i))
                legs_[i].moveTipLocal(posture_.tip(i));
        }
    }

    void HexapodClass::processMovement(MovementMode mode, int elapsed) {
        process(mode, WalkCommand(), elapsed);
    }

    void HexapodClass::process(MovementMode mode, const WalkCommand& walk, int elapsed) {
        if (posture_.state() != Posture::STANDING) {
            movePosture(elapsed);
            return;
        }
        if (posture_.wantsUp()) {
            processStanding(mode, walk, elapsed);
            return;
        }
        // lie down: first end walking or a pose in the standby position
        processStanding(MOVEMENT_STANDBY, WalkCommand(), elapsed);
        if (!walking_ && movement_.settledInStandby() && height_ == 0)
            movePosture(elapsed);
    }

    // normal: go back to the standby height
    void HexapodClass::updateHeight(bool normal, int elapsed) {
        float target = height_;
        if (normal)
            target = 0;
        else if (heightDirection_ && (walking_ || movement_.settledInStandby()))
            target = heightDirection_ > 0 ? config::kHeightMax : config::kHeightMin;

        const float step = config::kHeightSpeed * elapsed / 1000;
        float height = target;
        if (target > height_ + step)
            height = height_ + step;
        else if (target < height_ - step)
            height = height_ - step;

        if (!walking_ || gait_.heightPossible(height))
            height_ = height;
        gait_.setHeight(height_);
    }

    void HexapodClass::processStanding(MovementMode mode, const WalkCommand& walk, int elapsed) {
        // table movements (poses like rotate / twist) have priority,
        // the stick only walks while no such movement is requested
        const bool wantWalk = (mode == MOVEMENT_STANDBY) && !walk.isZero();

        // the poses are made for the standby height, wait until it is reached
        updateHeight(mode != MOVEMENT_STANDBY || !posture_.wantsUp(), elapsed);
        if (height_ != 0)
            mode = MOVEMENT_STANDBY;

        if (walking_) {
            // finish walking first: with a zero command the gait puts all
            // feet back to the neutral position and then reports idle
            gait_.setCommand(wantWalk ? walk : WalkCommand());
            gait_.update(elapsed);
            moveLegs(gait_.locations());
            if (gait_.idle()) {
                walking_ = false;
            }
            return;
        }

        if (wantWalk && mode_ == MOVEMENT_STANDBY && movement_.settledInStandby()) {
            // standby position == neutral position of the gait
            gait_.start(standbyLocations());
            gait_.setCommand(walk);
            gait_.update(elapsed);
            moveLegs(gait_.locations());
            walking_ = !gait_.idle();
            return;
        }

        // table based movement (also used to go back to standby before
        // walking starts, e.g. after a pose)
        if (mode_ != mode) {
            mode_ = mode;
            movement_.setMode(mode_);
        }

        moveLegs(movement_.next(elapsed));
    }

    void HexapodClass::moveLegs(const Locations& location) {
        // body higher = all feet lower
        const Point3D offset(0, 0, height_);
        for(int i=0;i<6;i++) {
            legs_[i].moveTip(location.get(i) - offset);
        }
    }

    bool HexapodClass::calibrationSave() {

        short data[6*3*2];

        for(int i=0;i<6;i++) {
            for(int j=0;j<3;j++) {
                int offset, scale;
                legs_[i].get(j)->getParameter(offset, scale);
                data[2*3*i + 2*j] = (short)offset;
                data[2*3*i + 2*j + 1] = (short)scale;
            }
        }

        return LFLASH_OK == LFlash.write(
            "HEXAPOD",
            "CALI",
            LFLASH_RAW_DATA,
            (const uint8_t *)data,
            sizeof(data)
        );

    }

    void HexapodClass::calibrationGet(int legIndex, int partIndex, int& offset, int& scale) {
        legs_[legIndex].get(partIndex)->getParameter(offset, scale);
    }

    void HexapodClass::calibrationSet(int legIndex, int partIndex, int offset, int scale) {
        legs_[legIndex].get(partIndex)->setParameter(offset, scale);
    }

    int HexapodClass::calibrationTest(int legIndex, int partIndex, float angle) {
        auto servo = legs_[legIndex].get(partIndex);
        calibrationTarget_[legIndex][partIndex] = angle;
        if (servo->getPulse() == 0)     // first move: position unknown
            servo->setAngle(angle, true);
        return servo->pulseFor(angle, true);
    }

    void HexapodClass::calibrationProcess(int elapsed) {
        if (elapsed > config::kCalibrationMaxStep)
            elapsed = config::kCalibrationMaxStep;
        const float step = config::kCalibrationSpeed * elapsed / 1000;

        for(int i=0;i<6;i++) {
            for(int j=0;j<3;j++) {
                auto servo = legs_[i].get(j);
                const float target = calibrationTarget_[i][j];
                const float angle = servo->getAngle();
                if (servo->getPulse() == 0 || angle == target)
                    continue;
                if (target > angle + step)
                    servo->setAngle(angle + step, true);
                else if (target < angle - step)
                    servo->setAngle(angle - step, true);
                else
                    servo->setAngle(target, true);
            }
        }
    }

    void HexapodClass::calibrationReset() {
        for(int i=0;i<6;i++) {
            for(int j=0;j<3;j++) {
                // the old values go to the serial log, so they are not lost
                int offset, scale;
                legs_[i].get(j)->getParameter(offset, scale);
                LOG_INFO("Calibration reset: leg %d joint %d had offset=%d scale=%d", i, j, offset, scale);
                legs_[i].get(j)->setParameter(0, 0);
            }
        }
        calibrationSave();
    }

    void HexapodClass::calibrationDeleteOld() {
        short version = 0;
        uint32_t size = sizeof(version);
        auto status = LFlash.read("HEXAPOD", "CALVER", (uint8_t *)&version, &size);
        if (status == LFLASH_OK && size == sizeof(version) && version == config::kCalibrationVersion)
            return;

        // the old values go to the serial log, the servos are not moved
        calibrationLoad();
        for(int i=0;i<6;i++) {
            for(int j=0;j<3;j++) {
                int offset, scale;
                legs_[i].get(j)->getParameter(offset, scale);
                LOG_INFO("Old calibration deleted: leg %d joint %d had offset=%d scale=%d", i, j, offset, scale);
                legs_[i].get(j)->setParameter(0, 0, false);
            }
        }

        // store the number only after the values were deleted
        version = config::kCalibrationVersion;
        if (!calibrationSave() ||
            LFlash.write("HEXAPOD", "CALVER", LFLASH_RAW_DATA, (const uint8_t *)&version, sizeof(version)) != LFLASH_OK)
            LOG_INFO("Deleting the old calibration failed");
    }

    void HexapodClass::calibrationLoad() {
        short data[6*3*2] = {0};
        uint32_t size = sizeof(data);

        auto status = LFlash.read(
            "HEXAPOD",
            "CALI",
            (uint8_t *)data,
            &size
        );

        if (status != LFLASH_OK || size != sizeof(data)) {
            // nothing saved yet or invalid data: use neutral calibration
            LOG_INFO("No valid calibration in flash (status=%d, size=%d)", (int)status, (int)size);
            for (auto& d : data)
                d = 0;
        }

        for(int i=0;i<6;i++) {
            for(int j=0;j<3;j++) {
                legs_[i].get(j)->setParameter(data[2*3*i + 2*j], data[2*3*i + 2*j + 1], false);
            }
        }
    }

}
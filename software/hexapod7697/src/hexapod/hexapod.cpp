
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

        LFlash.begin();
        calibrationLoad();

        // rise slowly to standby (not in setting mode: calibration needs
        // the servos at their test angles)
        if (!setting) {
            standUp();
            processMovement(MOVEMENT_STANDBY);
        }

        LOG_INFO("Hexapod init done.");
    }

    //
    // After power on the servo positions are unknown and the first command
    // makes them jump. So the first pose is a low sitting pose (close to
    // how the hexapod lies when switched off), then the body rises slowly
    // and smoothly to standby height. The feet stay where they are.
    //
    void HexapodClass::standUp() {
        const Locations& stand = standbyLocations();
        Locations sit = stand;
        for (int i = 0; i < 6; i++)
            sit.at(i).z_ += config::kStandUpLower;

        moveLegs(sit);
        delay(config::kStandUpSettle);

        const int step = 10;
        for (int t = step; t <= config::kStandUpDuration; t += step) {
            float u = (float)t / config::kStandUpDuration;
            u = u * u * (3 - 2 * u);    // smooth start and end
            Locations pos = sit;
            pos += (stand - sit) * u;
            moveLegs(pos);
            delay(step);
        }
        moveLegs(stand);
    }

    void HexapodClass::processMovement(MovementMode mode, int elapsed) {
        process(mode, WalkCommand(), elapsed);
    }

    void HexapodClass::process(MovementMode mode, const WalkCommand& walk, int elapsed) {
        // table movements (poses like rotate / twist) have priority,
        // the stick only walks while no such movement is requested
        const bool wantWalk = (mode == MOVEMENT_STANDBY) && !walk.isZero();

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
        for(int i=0;i<6;i++) {
            legs_[i].moveTip(location.get(i));
        }
    }

    void HexapodClass::calibrationSave() {

        short data[6*3*2];

        for(int i=0;i<6;i++) {
            for(int j=0;j<3;j++) {
                int offset, scale;
                legs_[i].get(j)->getParameter(offset, scale);
                data[2*3*i + 2*j] = (short)offset;
                data[2*3*i + 2*j + 1] = (short)scale;
            }
        }

        LFlash.write(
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
        servo->setAngle(angle, true);
        return servo->getPulse();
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
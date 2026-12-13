#pragma once

#include "movement.h"
#include "gait.h"
#include "leg.h"

namespace hexapod {

    class HexapodClass {
    public:
        HexapodClass();

        // init

        void init(bool setting = false);

        // Movement API

        void processMovement(MovementMode mode, int elapsed = 0);

        // mode: table movement (pose), MOVEMENT_STANDBY lets the stick walk
        // walk: stick command for the real-time gait
        void process(MovementMode mode, const WalkCommand& walk, int elapsed);

        // Calibration API

        void calibrationSave(); // write to flash
        void calibrationGet(int legIndex, int partIndex, int& offset, int& scale);  // read servo setting
        void calibrationSet(int legIndex, int partIndex, int offset, int scale);    // update servo setting
        int calibrationTest(int legIndex, int partIndex, float angle);              // test servo setting, returns pulse (us)
        void calibrationReset(); // set all servos to neutral (0) and write to flash

    private:
        void calibrationLoad(); // read from flash

        void moveLegs(const Locations& location);
        void standUp();

    private:
        MovementMode mode_;
        Movement movement_;
        Leg legs_[6];
        Gait gait_;
        bool walking_ = false;
    };

    extern HexapodClass Hexapod;
}
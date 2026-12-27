#pragma once

#include "base.h"
#include "leg.h"

namespace hexapod {

    //
    // Calibration of the 18 servos: offset and scale of each servo, stored in
    // the flash, and the slow test moves of the setting mode.
    //
    class Calibration {
    public:
        // legs: array of kLegCount legs
        explicit Calibration(Leg* legs): legs_{legs} {
        }

        // Read the values from the flash. An outdated calibration is deleted
        // before, once per kCalibrationVersion. Does not move the servos.
        void init();

        bool save();        // write to flash
        void reset();       // set all servos to neutral (0) and write to flash

        void get(int legIndex, int jointIndex, int& offset, int& scale);
        void set(int legIndex, int jointIndex, int offset, int scale);

        // process() moves the servo slowly to this angle (the first move after
        // power on is done at once). Returns the pulse at the end of the move (us).
        int test(int legIndex, int jointIndex, float angle);

        // speed: degree/s, returns true while a servo is still moving
        bool process(int elapsed, float speed);

    private:
        void load();
        void deleteOld();
        void neutralize(const char* reason, bool update);

        Servo& servo(int legIndex, int jointIndex) { return legs_[legIndex].servo(jointIndex); }

    private:
        Leg* legs_;
        float target_[kLegCount][kJointCount] = {};     // degree
    };

}

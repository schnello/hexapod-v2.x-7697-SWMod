#pragma once

#include "movement.h"
#include "gait.h"
#include "leg.h"
#include "posture.h"
#include "gesture.h"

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

        // lie down (legs stretched out, servos off) or stand up again.
        // The move itself is done by process().
        void toggleRest();
        void lieDown() { posture_.lieDown(); }
        bool wantsUp() const { return posture_.wantsUp(); }
        // lying with the servos switched off
        bool lying() const { return posture_.state() == Posture::OFF && !posture_.wantsUp(); }

        // Attack gesture with the front legs, played once. If the hexapod
        // walks, it stops first. Ignored while it does not stand.
        void attack();

        // move the body slowly up (1) or down (-1), 0: stop. Standing and
        // walking only. Poses and lying down go back to the standby height first.
        void moveHeight(int direction) { heightDirection_ = direction; }
        float height() const { return height_; }    // mm, relative to standby

        // Calibration API

        bool calibrationSave(); // write to flash
        void calibrationGet(int legIndex, int partIndex, int& offset, int& scale);  // read servo setting
        void calibrationSet(int legIndex, int partIndex, int offset, int scale);    // update servo setting
        // test servo setting: calibrationProcess() moves the servo slowly to
        // this angle, returns the pulse at the end of the move (us)
        int calibrationTest(int legIndex, int partIndex, float angle);
        // speed: degree/s, returns true while a servo is still moving
        bool calibrationProcess(int elapsed, float speed);
        void calibrationReset(); // set all servos to neutral (0) and write to flash

    private:
        void calibrationLoad(); // read from flash
        void calibrationDeleteOld(); // once per kCalibrationVersion

        void moveLegs(const Locations& location);
        void moveGesture();
        void movePosture(int elapsed);
        void updateHeight(bool normal, int elapsed);
        void processStanding(MovementMode mode, const WalkCommand& walk, int elapsed);

    private:
        MovementMode mode_;
        Movement movement_;
        Leg legs_[6];
        Gait gait_;
        Posture posture_;
        Gesture gesture_;
        bool attackRequested_ = false;
        float calibrationTarget_[6][3] = {};
        bool walking_ = false;
        float height_ = 0;
        int heightDirection_ = 0;
    };

    extern HexapodClass Hexapod;
}
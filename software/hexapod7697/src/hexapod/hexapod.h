#pragma once

#include "calibration.h"
#include "gait.h"
#include "gesture.h"
#include "leg.h"
#include "movement.h"
#include "posture.h"

namespace hexapod {

    class HexapodClass {
    public:
        HexapodClass();

        // setting: calibration, the hexapod does not stand up
        void init(bool setting = false);

        // Call regularly, elapsed: ms since the last call (at least 1).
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
        // standing and not about to lie down: only then walking, poses, body
        // height and the attack gesture are possible
        bool standing() const { return posture_.state() == Posture::STANDING && posture_.wantsUp(); }

        // Attack gesture with the front legs, played once. If the hexapod
        // walks, it stops first. Ignored while it does not stand.
        void attack();

        // move the body slowly up (1) or down (-1), 0: stop. Standing and
        // walking only. Poses and lying down go back to the standby height first.
        void moveHeight(int direction) { heightDirection_ = direction; }

        // offsets and test moves of the setting mode
        Calibration& calibration() { return calibration_; }

    private:
        void processPosture(int elapsed);
        void processStanding(MovementMode mode, const WalkCommand& walk, int elapsed);
        void processWalking(const WalkCommand& walk, int elapsed);
        void processGesture(int elapsed);
        void updateHeight(bool normal, int elapsed);
        void moveLegs(const Locations& locations);

        // in the standby position, not walking or on the way back from a pose
        bool inStandby() const { return !walking_ && movement_.settledInStandby(); }

    private:
        Leg legs_[kLegCount];
        Calibration calibration_;
        Movement movement_;
        Gait gait_;
        Posture posture_;
        Gesture gesture_;
        bool attackRequested_ = false;
        bool walking_ = false;
        float height_ = 0;      // mm, relative to standby
        int heightDirection_ = 0;
    };

    extern HexapodClass Hexapod;
}

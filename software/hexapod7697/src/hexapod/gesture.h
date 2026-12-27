#pragma once

#include "base.h"

namespace hexapod {

    //
    // Attack gesture, played once: the body moves back over the four other
    // legs, both front legs are raised and strike forward twice, then
    // everything goes back to standby. Starts and ends in standby.
    //
    // The body has to move first: without the front legs the middle feet are
    // the front edge of the support, and they are level with the body center.
    //
    // No Arduino dependency, so it can be tested on a PC.
    //
    class Gesture {
    public:
        void start();
        bool active() const { return active_; }

        // advance by elapsed ms
        void update(int elapsed);

        // how far the body is moved back (mm) = all feet forward
        float shift() const { return shift_; }

        // front legs: 0 = foot on the ground, 1 = raised
        float raised() const { return raised_; }

        // joint angles of a raised front leg (degree), right: front right leg
        void frontAngles(bool right, float angles[kJointCount]) const;

    private:
        bool active_ = false;
        int step_ = 0;
        int time_ = 0;          // ms in this step
        float shift_ = 0;
        float raised_ = 0;
        float strike_ = 0;      // 0 = drawn back, 1 = struck forward
    };

}

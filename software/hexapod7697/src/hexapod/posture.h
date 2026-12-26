#pragma once

#include "base.h"

namespace hexapod {

    //
    // Slow change between lying (legs stretched out, servos switched off)
    // and standing. Used after power on and by the remote button.
    //
    //   OFF         lying, no pulses: the servos are free
    //   STRETCH     legs go to the stretched pose, one after the other. The
    //               servo positions are unknown here, so this move cannot be
    //               slowed down. The body lies on the ground and the feet
    //               are in the air: the servos only carry the legs.
    //   MOVE        one path, played forward to stand up, backward to lie down:
    //               1. feet move inward in the air
    //               2. feet move straight down, this lifts the body
    //               3. pairs of opposite legs step to the standby position,
    //                  4 legs stay on the ground
    //   SETTLE      stretched again, waits before the servos are switched off
    //   STANDING    done, walking and poses are possible
    //
    // No Arduino dependency, so it can be tested on a PC.
    //
    class Posture {
    public:
        enum State {
            OFF = 0,
            STRETCH,
            MOVE,
            SETTLE,
            STANDING
        };

        // can be called at any time, a running move turns around
        void standUp() { up_ = true; }
        void lieDown() { up_ = false; }

        bool wantsUp() const { return up_; }
        State state() const { return state_; }

        // advance by elapsed ms
        void update(int elapsed);

        // false: leave this leg alone (STRETCH: not its turn yet)
        bool legActive(int leg) const;

        // foot position in the local coordinate system of the leg
        Point3D tip(int leg) const;

    private:
        State state_ = OFF;
        bool up_ = false;
        int time_ = 0;      // ms, in STRETCH / SETTLE: since start, in MOVE: position on the path
    };

}

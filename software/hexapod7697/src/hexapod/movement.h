#pragma once

#include "base.h"

namespace hexapod {

    enum MovementMode {
        MOVEMENT_STANDBY = 0,
        MOVEMENT_FORWARDSLOW,
        MOVEMENT_FORWARD,
        MOVEMENT_FORWARDFAST,
        MOVEMENT_BACKWARDSLOW,
        MOVEMENT_BACKWARD,
        MOVEMENT_BACKWARDFAST,
        MOVEMENT_TURNLEFTSLOW,
        MOVEMENT_TURNLEFT,
        MOVEMENT_TURNLEFTFAST,
        MOVEMENT_TURNRIGHTSLOW,
        MOVEMENT_TURNRIGHT,
        MOVEMENT_TURNRIGHTFAST,
        MOVEMENT_SHIFTLEFTSLOW,
        MOVEMENT_SHIFTLEFT,
        MOVEMENT_SHIFTLEFTFAST,
        MOVEMENT_SHIFTRIGHTSLOW,
        MOVEMENT_SHIFTRIGHT,
        MOVEMENT_SHIFTRIGHTFAST,
   
        MOVEMENT_ROTATEX,
        MOVEMENT_ROTATEY,
        MOVEMENT_ROTATEZ,
        MOVEMENT_TWIST,

        MOVEMENT_TOTAL,
    };

    inline MovementMode operator++ (MovementMode& m, int) {
        if (m < MOVEMENT_TOTAL)
            m = static_cast<MovementMode>(static_cast<int>(m) + 1);
        return m;
    }

    inline MovementMode operator-- (MovementMode& m, int) {
        if (m < MOVEMENT_TOTAL)
            m = static_cast<MovementMode>(static_cast<int>(m) - 1);
        return m;
    }


    // neutral foot positions (standby)
    const Locations& standbyLocations();

    struct MovementTable {
        const Locations* table;
        int length;
        int stepDuration;
        const int* entries;
        int entriesCount;
    };

    class Movement {
    public:
        Movement(MovementMode mode);

        void setMode(MovementMode newMode);

        const Locations& next(int elapsed);

        // true when in standby mode and the standby position is reached
        bool settledInStandby() const;

    private:
        MovementMode mode_;
        Locations position_;
        int index_;             // index in mode position table
        bool transiting_;       // if still in transiting to new mode
        int remainTime_;
        bool reached_;          // first target point of the mode reached
    };

}

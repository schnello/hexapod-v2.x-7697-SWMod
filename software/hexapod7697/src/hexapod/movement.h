#pragma once

#include "base.h"

namespace hexapod {

    // Poses, played from the tables in movement_table.h. Walking is not a
    // movement, it is computed in gait.cpp.
    enum MovementMode {
        MOVEMENT_STANDBY = 0,
        MOVEMENT_ROTATEX,
        MOVEMENT_ROTATEY,
        MOVEMENT_ROTATEZ,
        MOVEMENT_TWIST
    };

    // neutral foot positions (standby)
    const Locations& standbyLocations();

    struct MovementTable {
        const Locations* table;
        int length;
        int stepDuration;       // ms
        const int* entries;     // steps where the movement can begin
        int entriesCount;
    };

    const MovementTable& movementTable(MovementMode mode);

    class Movement {
    public:
        void setMode(MovementMode newMode);
        MovementMode mode() const { return mode_; }

        // Advance by elapsed ms (at least 1).
        const Locations& next(int elapsed);

        // jump to the next target point
        void finishStep();

        // true when in standby mode and the standby position is reached
        bool settledInStandby() const;

    private:
        MovementMode mode_ = MOVEMENT_STANDBY;
        Locations position_ {};
        int index_ = 0;         // index in the table of the mode
        int remainTime_ = 0;    // ms until the point at index_ is reached
        bool reached_ = false;  // first target point of the mode reached
    };

}

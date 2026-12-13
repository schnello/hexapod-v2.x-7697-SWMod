#include "movement.h"
#include "debug.h"
#include "config.h"

#include <cstdlib>

namespace hexapod {

    extern const MovementTable& standbyTable();
    extern const MovementTable& forwardslowTable();
    extern const MovementTable& forwardTable();
    extern const MovementTable& forwardfastTable();
    extern const MovementTable& backwardslowTable();
    extern const MovementTable& backwardTable();
    extern const MovementTable& backwardfastTable();
    extern const MovementTable& turnleftslowTable();
    extern const MovementTable& turnleftTable();
    extern const MovementTable& turnleftfastTable();
    extern const MovementTable& turnrightslowTable();
    extern const MovementTable& turnrightTable();
    extern const MovementTable& turnrightfastTable();
    extern const MovementTable& shiftleftslowTable();
    extern const MovementTable& shiftleftTable();
    extern const MovementTable& shiftleftfastTable();
    extern const MovementTable& shiftrightslowTable();
    extern const MovementTable& shiftrightTable();
    extern const MovementTable& shiftrightfastTable();
    extern const MovementTable& rotatexTable();
    extern const MovementTable& rotateyTable();
    extern const MovementTable& rotatezTable();
    extern const MovementTable& twistTable();

    const MovementTable kTable[MOVEMENT_TOTAL] {
        standbyTable(),
        forwardslowTable(),
        forwardTable(),
        forwardfastTable(),
        backwardslowTable(),
        backwardTable(),
        backwardfastTable(),
        turnleftslowTable(),
        turnleftTable(),
        turnleftfastTable(),
        turnrightslowTable(),
        turnrightTable(),
        turnrightfastTable(),
        shiftleftslowTable(),
        shiftleftTable(),
        shiftleftfastTable(),
        shiftrightslowTable(),
        shiftrightTable(),
        shiftrightfastTable(),
        rotatexTable(),
        rotateyTable(),
        rotatezTable(),
        twistTable(),
    };

    Movement::Movement(MovementMode mode):
        mode_{mode}, position_{}, index_{0}, transiting_{false}, remainTime_{0}, reached_{false}
    {
    }

    bool Movement::settledInStandby() const {
        return mode_ == MOVEMENT_STANDBY && reached_;
    }

    void Movement::setMode(MovementMode newMode) {

        if (!kTable[newMode].entries) {
            LOG_INFO("Error: null movement of mode(%d)!", newMode);
            return;
        }

        mode_ = newMode;

        const MovementTable& table = kTable[mode_];

        index_ = table.entries[std::rand() % table.entriesCount];
        reached_ = false;
        remainTime_ = config::movementSwitchDuration > table.stepDuration ? config::movementSwitchDuration : table.stepDuration;
    }

    const Locations& Movement::next(int elapsed) {

        const MovementTable& table = kTable[mode_];

        if (elapsed <= 0)
            elapsed = table.stepDuration;

        // Advance by the given time. If it covers more than the rest of
        // the current step, the remainder is carried over to the next
        // step(s) instead of being dropped, so the gait speed does not
        // depend on how long one loop iteration takes.
        while (elapsed > 0) {
            if (remainTime_ <= 0) {
                index_ = (index_ + 1)%table.length;
                remainTime_ = table.stepDuration;
            }

            if (elapsed < remainTime_) {
                auto ratio = (float)elapsed / remainTime_;
                position_ += (table.table[index_] - position_)*ratio;
                remainTime_ -= elapsed;
                break;
            }

            // current target point reached
            position_ = table.table[index_];
            reached_ = true;
            elapsed -= remainTime_;
            remainTime_ = 0;
        }

        return position_;
    }
}

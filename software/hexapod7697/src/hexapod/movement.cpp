#include "movement.h"
#include "config.h"

#include <cstdlib>

namespace hexapod {

    bool Movement::settledInStandby() const {
        return mode_ == MOVEMENT_STANDBY && reached_;
    }

    void Movement::setMode(MovementMode newMode) {
        mode_ = newMode;

        const MovementTable& table = movementTable(mode_);

        index_ = table.entries[std::rand() % table.entriesCount];
        reached_ = false;
        remainTime_ = config::movementSwitchDuration > table.stepDuration ? config::movementSwitchDuration : table.stepDuration;
    }

    void Movement::finishStep() {
        next(remainTime_ > 0 ? remainTime_ : movementTable(mode_).stepDuration);
    }

    const Locations& Movement::next(int elapsed) {
        const MovementTable& table = movementTable(mode_);

        // Advance by the given time. If it covers more than the rest of
        // the current step, the remainder is carried over to the next
        // step(s) instead of being dropped, so the speed does not
        // depend on how long one loop iteration takes.
        while (elapsed > 0) {
            if (remainTime_ <= 0) {
                index_ = (index_ + 1) % table.length;
                remainTime_ = table.stepDuration;
            }

            if (elapsed < remainTime_) {
                const float ratio = (float)elapsed / remainTime_;
                position_ += (table.table[index_] - position_) * ratio;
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

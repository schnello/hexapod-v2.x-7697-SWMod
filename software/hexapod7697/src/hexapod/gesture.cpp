#include "gesture.h"
#include "config.h"

using namespace hexapod::config;

namespace hexapod {

    namespace {
        // values at the end of each step
        struct Step {
            int duration;       // ms
            float shift;        // part of kAttackShift
            float raised;
            float strike;
        };

        const Step kSteps[] = {
            { 1200, 1, 0, 0 },      // body back
            {  900, 1, 1, 0 },      // raise the front legs
            {  500, 1, 1, 0 },      // threaten
            {  300, 1, 1, 1 },      // strike
            {  400, 1, 1, 0 },
            {  300, 1, 1, 1 },      // strike
            {  400, 1, 1, 0 },
            {  300, 1, 1, 0 },
            {  900, 1, 0, 0 },      // feet down
            { 1200, 0, 0, 0 },      // body forward
        };
        const int kStepCount = sizeof(kSteps) / sizeof(kSteps[0]);

        // body (inward to the front), thigh, foot
        const float kDrawn[3] = { 30, 65, 50 };
        const float kStruck[3] = { 38, 12, 50 };

        float mix(float a, float b, float u) {
            return a + (b - a) * u;
        }
    }

    void Gesture::start() {
        active_ = true;
        step_ = 0;
        time_ = 0;
        shift_ = 0;
        raised_ = 0;
        strike_ = 0;
    }

    void Gesture::update(int elapsed) {
        if (!active_)
            return;

        time_ += elapsed;
        while (time_ >= kSteps[step_].duration) {
            time_ -= kSteps[step_].duration;
            if (++step_ == kStepCount) {
                active_ = false;
                shift_ = raised_ = strike_ = 0;
                return;
            }
        }

        const Step& to = kSteps[step_];
        const Step from = step_ ? kSteps[step_ - 1] : Step{ 0, 0, 0, 0 };
        float u = (float)time_ / to.duration;
        u = u * u * (3 - 2 * u);    // smooth start and end
        shift_ = kAttackShift * mix(from.shift, to.shift, u);
        raised_ = mix(from.raised, to.raised, u);
        strike_ = mix(from.strike, to.strike, u);
    }

    void Gesture::frontAngles(bool right, float angles[3]) const {
        for (int j = 0; j < 3; j++)
            angles[j] = mix(kDrawn[j], kStruck[j], strike_);
        if (!right)
            angles[0] = -angles[0];     // the legs are mirrored
    }

}

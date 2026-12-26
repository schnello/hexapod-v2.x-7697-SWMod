#include "posture.h"
#include "config.h"

#include <cmath>

using namespace hexapod::config;

namespace hexapod {

    namespace {
        const float kPi = 3.14159265f;

        const int kStepPairs = 3;       // legs 0+3, 1+4, 2+5
        const int kPathDuration = kRestPullDuration + kStandUpDuration + kStepPairs * kRestStepDuration;
        const int kStretchDuration = 6 * kRestLegDelay + kRestSettle;

        // 0..1, smooth start and end
        float smooth(float u) {
            if (u <= 0)
                return 0;
            if (u >= 1)
                return 1;
            return u * u * (3 - 2 * u);
        }

        float mix(float a, float b, float u) {
            return a + (b - a) * u;
        }
    }

    void Posture::update(int elapsed) {
        switch (state_) {
        case OFF:
            if (up_) {
                state_ = STRETCH;
                time_ = 0;
            }
            break;
        case STRETCH:
            time_ += elapsed;
            if (time_ >= kStretchDuration) {
                state_ = up_ ? MOVE : SETTLE;
                time_ = 0;
            }
            break;
        case MOVE:
            time_ += up_ ? elapsed : -elapsed;
            if (time_ >= kPathDuration) {
                time_ = kPathDuration;
                state_ = STANDING;
            }
            else if (time_ <= 0) {
                time_ = 0;
                state_ = SETTLE;
            }
            break;
        case SETTLE:
            if (up_) {
                state_ = MOVE;
                time_ = 0;
                break;
            }
            time_ += elapsed;
            if (time_ >= kRestSettle)
                state_ = OFF;
            break;
        case STANDING:
            if (!up_) {
                state_ = MOVE;
                time_ = kPathDuration;
            }
            break;
        }
    }

    bool Posture::legActive(int leg) const {
        if (state_ == OFF)
            return false;
        if (state_ == STRETCH)
            return time_ >= leg * kRestLegDelay;
        return true;
    }

    Point3D Posture::tip(int leg) const {
        // position on the path, 0 = stretched, kPathDuration = standing
        const int t = state_ == MOVE ? time_ : (state_ == STANDING ? kPathDuration : 0);

        const float pull = smooth((float)t / kRestPullDuration);
        const float rise = smooth((float)(t - kRestPullDuration) / kStandUpDuration);
        const int stepStart = kRestPullDuration + kStandUpDuration + (leg % kStepPairs) * kRestStepDuration;
        const float step = smooth((float)(t - stepStart) / kRestStepDuration);

        const float reach = mix(mix(kRestReach, kRestFootReach, pull), kStandReach, step);
        const float z = mix(kRestZ, kStandZ, rise) + kRestStepLift * std::sin(kPi * step);

        return Point3D(kLegRootToJoint1 + reach, 0, z);
    }

}

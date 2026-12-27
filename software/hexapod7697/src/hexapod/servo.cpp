#include "servo.h"
#include "config.h"
#include "debug.h"

#include "hal/pwm.h"

namespace hexapod {

    namespace {
        // if freq = 240, 1 tick = 1000000 / (240*4096) ~= 1us
        // if freq = 120, 1 tick = 1000000 / (120*4096) ~= 2us
        const int kFrequency = 120;
        const int kTickUs = 2;
        // bit 12 of the OFF value is the "full OFF" bit of the PCA9685
        const int kFullOff = 4096;
        // 0 degree is the same pulse for every joint
        const int kServoMiddle = 1500;
        const int kServoUsPerDegree = 10;

        hal::PCA9685 pwmLeft(0x41);
        hal::PCA9685 pwmRight(0x40);

        // channel of the body servo of each leg, thigh and foot follow
        struct Channel {
            hal::PCA9685& pwm;
            int first;
        };
        const Channel kChannels[kLegCount] = {
            { pwmRight, 5 },    // front right
            { pwmRight, 2 },    // right
            { pwmRight, 8 },    // rear right
            { pwmLeft,  8 },    // rear left
            { pwmLeft,  2 },    // left
            { pwmLeft,  5 },    // front left
        };
    }

    // The servos (MG92B without end stop) jump the long way round at
    // 520 us, at 2500 us they still hold. No pulse may get near that.
    const Servo::Limit Servo::kNormalLimit[kJointCount] = {
        {-45, 45, 900, 2100},   // body
        {-45, 75, 650, 2100},   // thigh, inverse: +75 degree = 750 us
        {-60, 60, 800, 2200},   // foot, +-60 degree = 900 to 2100 us, rest for the offset
    };

    // thigh and foot with stretch = true: half a turn
#if SERVO_TEST_ONLY
    // wider, to find the pulse where a loose servo jumps back
    const Servo::Limit Servo::kStretchLimit = {-110, 110, 500, 2500};
#else
    const Servo::Limit Servo::kStretchLimit = {-90, 90, 600, 2400};
#endif

    void Servo::init() {
        pwmLeft.begin();
        pwmLeft.setPWMFreq(kFrequency);
        pwmRight.begin();
        pwmRight.setPWMFreq(kFrequency);
    }

    Servo::Servo(int legIndex, int jointIndex):
        legIndex_{legIndex},
        jointIndex_{jointIndex}
    {
    }

    // the body joint has no wider range
    const Servo::Limit& Servo::limit(bool stretch) const {
        return stretch && jointIndex_ != JOINT_BODY ? kStretchLimit : kNormalLimit[jointIndex_];
    }

    void Servo::setAngle(float angle, bool stretch) {
        stretch_ = stretch;
        if (angle != angle) {   // NaN, e.g. unreachable tip position
            LOG_INFO("invalid angle[%d]", legIndex_ * kJointCount + jointIndex_);
            return;
        }
        angle_ = limitAngle(angle, stretch);
        pulse_ = pulseFor(angle_, stretch);
        writePWM(pulse_ / kTickUs);
        LOG_DEBUG("setAngle(%.2f, %d)", angle_, pulse_);
    }

    float Servo::limitAngle(float angle, bool stretch) const {
        const Limit& range = limit(stretch);
        if (angle >= range.minAngle && angle <= range.maxAngle)
            return angle;

        LOG_INFO("exceed[%d][%f]", legIndex_ * kJointCount + jointIndex_, angle);
        return angle > range.maxAngle ? range.maxAngle : range.minAngle;
    }

    int Servo::pulseFor(float angle, bool stretch) const {
        const Limit& range = limit(stretch);
        angle = limitAngle(angle, stretch);

        if (jointIndex_ == JOINT_THIGH)     // mounted the other way round
            angle = -angle;

        const int us = kServoMiddle + offset_ + angle*kServoUsPerDegree*(1+0.01*scale_);
        if (us > range.maxUs)
            return range.maxUs;
        if (us < range.minUs)
            return range.minUs;
        return us;
    }

    void Servo::off() {
        writePWM(kFullOff);
        pulse_ = 0;
    }

    void Servo::writePWM(int off) const {
        const Channel& channel = kChannels[legIndex_];
        channel.pwm.setPWM(channel.first + jointIndex_, 0, off);
    }

}

#include "servo.h"
#include "config.h"
#include "debug.h"

#include "hal/pwm.h"

namespace hexapod { 

    namespace {
        // if freq = 240, 1 tick = 1000000 / (240*4096) ~= 1us
        // if freq = 120, 1 tick = 1000000 / (120*4096) ~= 2us
        const static int kFrequency = 120;
        const static int kTickUs = 2;
        // 0 degree is the same pulse for every joint
        const static int kServoMiddle = 1500;
        const static int kServoUsPerDegree = 10;

        // The servos (MG92B without end stop) jump the long way round at
        // 520 us, at 2500 us they still hold. No pulse may get near that.

        // normal range of each joint (body, thigh, foot)
        struct JointLimit {
            float minAngle;
            float maxAngle;
            int minUs;
            int maxUs;
        };
        const static JointLimit kJointLimit[3] = {
            {-45, 45, 900, 2100},
            {-45, 75, 650, 2100},   // inverse: +75 degree = 750 us
            {-60, 60, 800, 2200},   // +-60 degree = 900 to 2100 us, rest for the offset
        };

        // thigh and foot with stretch = true: half a turn
#if SERVO_TEST_ONLY
        // wider, to find the pulse where a loose servo jumps back
        const static float kStretchAngle = 110.0;
        const static int kServoMinStretch = 500;
        const static int kServoMaxStretch = 2500;
#else
        const static float kStretchAngle = 90.0;
        const static int kServoMinStretch = 600;
        const static int kServoMaxStretch = 2400;
#endif

        auto pwmLeft = hal::PCA9685(0x41);
        auto pwmRight = hal::PCA9685(0x40);
        bool pwmInited = false;
 
        void initPWM(void) {
            if (pwmInited)
                return;

            pwmLeft.begin();  
            pwmLeft.setPWMFreq(kFrequency);
            pwmRight.begin();  
            pwmRight.setPWMFreq(kFrequency);
            pwmInited = true;
        }

        int hexapod2pwm(int legIndex, int partIndex) {
            switch(legIndex) {
            case 0:     return 5 + partIndex;
            case 1:     return 2 + partIndex;
            case 2:     return 8 + partIndex;
            case 3:     return 16 + 8 + partIndex;
            case 4:     return 16 + 2 + partIndex;
            case 5:     return 16 + 5 + partIndex;
            default:    return 0;
            }
        }

        int pwm2hexapod(int pwm) {
            if(pwm >= 16+8)
                return 9 + pwm - (16+8);
            if(pwm >= 16+5)
                return 15 + pwm - (16+5);
            if(pwm >= 16+2)
                return 12 + pwm - (16+2);
            if(pwm >= 8)
                return 6 + pwm - (8);
            if(pwm >= 5)
                return 0 + pwm - (5);
            if(pwm >= 2)
                return 3 + pwm - (2);
            return -1;
        }

    }

    void Servo::init(void) {
        initPWM();
    }

    Servo::Servo(int legIndex, int partIndex) {
        pwmIndex_ = hexapod2pwm(legIndex, partIndex);
        inverse_ = partIndex == 1 ? true : false;
        partIndex_ = partIndex;
        angle_ = 0;
        stretch_ = false;
        pulse_ = 0;
        offset_ = 0;
        scale_ = 0;
    }

    void Servo::setAngle(float angle, bool stretch) {
        initPWM();

        stretch_ = stretch && partIndex_ != 0;
        if (angle != angle) {   // NaN, e.g. unreachable tip position
            LOG_INFO("invalid angle[%d]", pwm2hexapod(pwmIndex_));
            return;
        }
        angle_ = limitAngle(angle, stretch_);
        pulse_ = pulseFor(angle_, stretch_);
        writePWM(pulse_/kTickUs);
        LOG_DEBUG("setAngle(%.2f, %d)", angle_, pulse_);
    }

    float Servo::limitAngle(float angle, bool stretch) {
        const JointLimit& limit = kJointLimit[partIndex_];
        const float maxAngle = stretch ? kStretchAngle : limit.maxAngle;
        const float minAngle = stretch ? -kStretchAngle : limit.minAngle;
        if (angle > maxAngle) {
            LOG_INFO("exceed[%d][%f]", pwm2hexapod(pwmIndex_), angle);
            angle = maxAngle;
        }
        else if(angle < minAngle) {
            LOG_INFO("exceed[%d][%f]", pwm2hexapod(pwmIndex_), angle);
            angle = minAngle;
        }

        return angle;
    }

    int Servo::pulseFor(float angle, bool stretch) {
        const JointLimit& limit = kJointLimit[partIndex_];
        stretch = stretch && partIndex_ != 0;
        angle = limitAngle(angle, stretch);

        if (inverse_)
            angle = -angle;

        int us = kServoMiddle + offset_ + angle*kServoUsPerDegree*(1+0.01*scale_);
        const int maxUs = stretch ? kServoMaxStretch : limit.maxUs;
        const int minUs = stretch ? kServoMinStretch : limit.minUs;
        if (us > maxUs)
            us = maxUs;
        else if(us < minUs)
            us = minUs;

        return us;
    }

    void Servo::off(void) {
        initPWM();
        // bit 12 of the OFF value is the "full OFF" bit of the PCA9685
        writePWM(4096);
        pulse_ = 0;
    }

    void Servo::writePWM(int off) {
        if (pwmIndex_ < 16)
            pwmRight.setPWM(pwmIndex_, 0, off);
        else
            pwmLeft.setPWM(pwmIndex_ - 16, 0, off);
    }

    float Servo::getAngle(void) {
        return angle_;
    }

    int Servo::getPulse(void) {
        return pulse_;
    }

}
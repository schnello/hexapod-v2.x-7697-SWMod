#include "servo.h"
#include "debug.h"

#include "hal/pwm.h"

namespace hexapod { 

    namespace {
        // if freq = 240, 1 tick = 1000000 / (240*4096) ~= 1us
        // if freq = 120, 1 tick = 1000000 / (120*4096) ~= 2us
        const static int kFrequency = 120;
        const static int kTickUs = 2;
        const static int kServoMiddle = 1400;
        const static int kServoMax = 2000;
        const static int kServoMin = 800;
        const static int kServoRange = kServoMax-kServoMiddle;
        // foot joint with the leg straight (only with stretch = true)
        const static int kServoMaxStretch = 2300;
        const static float kFootStretchAngle = 90.0;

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
        adjust_angle_ = partIndex == 1 ? 15.0 : 0.0;
        range_ = partIndex == 0 ? 45 : 60;
        partIndex_ = partIndex;
        angle_ = 0;
        stretch_ = false;
        pulse_ = 0;
        offset_ = 0;
        scale_ = 0;
    }

    void Servo::setAngle(float angle, bool stretch) {
        initPWM();

        // valid range is [-range_, range_] shifted by adjust_angle_
        // (e.g. thigh: -45..75), so clamp to exactly these limits
        stretch_ = stretch && partIndex_ == 2;
        const float maxAngle = stretch_ ? kFootStretchAngle : range_ + adjust_angle_;
        const float minAngle = -range_ + adjust_angle_;
        if (angle != angle) {   // NaN, e.g. unreachable tip position
            LOG_INFO("invalid angle[%d]", pwm2hexapod(pwmIndex_));
            return;
        }
        if (angle > maxAngle) {
            LOG_INFO("exceed[%d][%f]", pwm2hexapod(pwmIndex_), angle);
            angle = maxAngle;
        }
        else if(angle < minAngle) {
            LOG_INFO("exceed[%d][%f]", pwm2hexapod(pwmIndex_), angle);
            angle = minAngle;
        }

        angle_ = angle;

        hal::PCA9685* pwm;
        int idx;
        if (pwmIndex_ < 16) {
            pwm = &pwmRight;
            idx = pwmIndex_;
        }
        else {
            pwm = &pwmLeft;
            idx = pwmIndex_ - 16;
        }
        angle -= adjust_angle_;
        if (inverse_)
            angle = -angle;

        int us = kServoMiddle + offset_ + angle*(kServoRange/60)*(1+0.01*scale_);
        const int maxUs = stretch_ ? kServoMaxStretch : kServoMax;
        if (us > maxUs)
            us = maxUs;
        else if(us < kServoMin)
            us = kServoMin;

        pulse_ = us;
        pwm->setPWM(idx, 0, us/kTickUs);
        LOG_DEBUG("setAngle(%.2f, %d)", angle, us);
    }

    float Servo::getAngle(void) {
        return angle_;
    }

    int Servo::getPulse(void) {
        return pulse_;
    }

}
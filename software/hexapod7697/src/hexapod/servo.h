#pragma once

#include "base.h"

namespace hexapod {

    class Servo {
    public:
        // start the PWM controllers, call before any other function
        static void init();

        Servo(int legIndex, int jointIndex);

        // angle: 0 means center (1500 us for every joint), normal range is
        // -45~45 (body), -45~75 (thigh), -60~60 (foot)
        // stretch: allow -90~90 (thigh and foot). Only for calibration,
        // walking and poses must stay in the normal range.
        void setAngle(float angle, bool stretch = false);
        float getAngle() const { return angle_; }
        void off();             // no pulse, the servo is free until the next setAngle()
        int getPulse() const { return pulse_; }     // last pulse width sent to the servo, us (0: none)
        int pulseFor(float angle, bool stretch = false) const;  // pulse width setAngle() would send, us

        void getParameter(int& offset, int& scale) const {
            offset = offset_;
            scale = scale_;
        }

        void setParameter(int offset, int scale, bool update = true) {
            offset_ = offset;
            scale_ = scale;
            if (update)
                setAngle(angle_, stretch_);
        }

    private:
        // range of a joint: angles in degree, pulse widths in us
        struct Limit {
            float minAngle;
            float maxAngle;
            int minUs;
            int maxUs;
        };
        static const Limit kNormalLimit[kJointCount];
        static const Limit kStretchLimit;

        const Limit& limit(bool stretch) const;
        float limitAngle(float angle, bool stretch) const;
        void writePWM(int off) const;   // off: ticks, 4096 = output off

    private:
        int legIndex_;
        int jointIndex_;
        float angle_ = 0;
        bool stretch_ = false;
        int pulse_ = 0;
        int offset_ = 0;        // us
        int scale_ = 0;         // percent
    };

}

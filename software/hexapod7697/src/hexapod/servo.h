#pragma once

namespace hexapod { 

    class Servo {
    public:
        static void init(void);

    public:
        Servo(int legIndex, int partIndex);

        // angle: 0 means center, range is -60~60
        // stretch: allow the foot joint up to +90 (leg straight). Only for
        // calibration, walking and poses must stay in the normal range.
        void setAngle(float angle, bool stretch = false);
        float getAngle(void);
        int getPulse(void);     // last pulse width sent to the servo, us

        void getParameter(int& offset, int& scale) {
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
        float angle_;
        bool stretch_;
        int pulse_;
        int partIndex_;
        int pwmIndex_;
        bool inverse_;
        int offset_;
        int scale_;
        int range_;
        float adjust_angle_;
    };

}
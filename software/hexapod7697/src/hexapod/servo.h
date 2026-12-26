#pragma once

namespace hexapod { 

    class Servo {
    public:
        static void init(void);

    public:
        Servo(int legIndex, int partIndex);

        // angle: 0 means center (1500 us for every joint), normal range is
        // -45~45 (body), -45~75 (thigh), -60~60 (foot)
        // stretch: allow -90~90 (thigh and foot). Only for calibration,
        // walking and poses must stay in the normal range.
        void setAngle(float angle, bool stretch = false);
        float getAngle(void);
        void off(void);         // no pulse, the servo is free until the next setAngle()
        int getPulse(void);     // last pulse width sent to the servo, us (0: none)
        int pulseFor(float angle, bool stretch = false);    // pulse width setAngle() would send, us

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
        float limitAngle(float angle, bool stretch);
        void writePWM(int off); // off: ticks, 4096 = output off

    private:
        float angle_;
        bool stretch_;
        int pulse_;
        int partIndex_;
        int pwmIndex_;
        bool inverse_;
        int offset_;
        int scale_;
    };

}
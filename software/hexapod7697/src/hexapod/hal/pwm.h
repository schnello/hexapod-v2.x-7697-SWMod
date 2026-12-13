#pragma once

#include <stdint.h>

namespace hexapod { namespace hal {

    //
    // Minimal driver for the NXP PCA9685 16 channel PWM controller (I2C).
    //
    // Built-in instead of the Adafruit library: its current versions
    // depend on Adafruit BusIO, which does not compile for the LinkIt 7697.
    //
    class PCA9685 {
    public:
        PCA9685(int i2cAddress = 0x40);

        void begin();
        void setPWMFreq(int freq);
        void setPWM(int index, int on, int off);

    private:
        uint8_t read8(uint8_t reg);
        void write8(uint8_t reg, uint8_t value);

    private:
        uint8_t addr_;
    };

}}

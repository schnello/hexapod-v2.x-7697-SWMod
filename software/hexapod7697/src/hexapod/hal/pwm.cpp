#include <Arduino.h>
#include <Wire.h>

#include "pwm.h"

namespace hexapod { namespace hal {

    namespace {
        // registers (PCA9685 datasheet)
        const uint8_t kMode1 = 0x00;
        const uint8_t kLed0OnL = 0x06;
        const uint8_t kPrescale = 0xFE;

        // MODE1 bits
        const uint8_t kMode1Sleep = 0x10;
        const uint8_t kMode1AutoIncrement = 0x20;
        const uint8_t kMode1Restart = 0x80;

        // internal oscillator, datasheet value
        const float kOscillatorHz = 25000000.0f;

        bool wireInited = false;
    }

    PCA9685::PCA9685(int i2cAddress): addr_((uint8_t)i2cAddress) {
    }

    void PCA9685::begin() {
        if (!wireInited) {
            Wire.begin();
            // Writing 18 servos per update at the default 100 kHz takes
            // longer than the 5 ms update interval; the PCA9685 supports
            // 400 kHz (Fast-mode).
            Wire.setClock(400000);
            wireInited = true;
        }

        // reset
        write8(kMode1, kMode1Restart);
        delay(10);
    }

    void PCA9685::setPWMFreq(int freq) {
        if (freq < 1)
            freq = 1;
        if (freq > 1526)
            freq = 1526;    // datasheet limit with internal oscillator

        // prescale = round(osc / (4096 * freq)) - 1
        float prescaleval = (kOscillatorHz / (freq * 4096.0f)) + 0.5f - 1;
        if (prescaleval < 3)
            prescaleval = 3;
        if (prescaleval > 255)
            prescaleval = 255;
        const uint8_t prescale = (uint8_t)prescaleval;

        // the prescaler can only be written in sleep mode
        const uint8_t oldmode = read8(kMode1);
        const uint8_t sleepmode = (oldmode & ~kMode1Restart) | kMode1Sleep;
        write8(kMode1, sleepmode);
        write8(kPrescale, prescale);
        write8(kMode1, oldmode);
        delay(5);   // oscillator start-up
        write8(kMode1, oldmode | kMode1Restart | kMode1AutoIncrement);
    }

    void PCA9685::setPWM(int index, int on, int off) {
        Wire.beginTransmission(addr_);
        Wire.write((uint8_t)(kLed0OnL + 4 * index));
        Wire.write((uint8_t)(on & 0xFF));
        Wire.write((uint8_t)((on >> 8) & 0x1F));
        Wire.write((uint8_t)(off & 0xFF));
        Wire.write((uint8_t)((off >> 8) & 0x1F));
        Wire.endTransmission();
    }

    uint8_t PCA9685::read8(uint8_t reg) {
        Wire.beginTransmission(addr_);
        Wire.write(reg);
        Wire.endTransmission();
        Wire.requestFrom(addr_, (uint8_t)1);
        return Wire.available() ? (uint8_t)Wire.read() : 0;
    }

    void PCA9685::write8(uint8_t reg, uint8_t value) {
        Wire.beginTransmission(addr_);
        Wire.write(reg);
        Wire.write(value);
        Wire.endTransmission();
    }

}}

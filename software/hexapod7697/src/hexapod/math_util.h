#pragma once

namespace hexapod {

    const float kPi = 3.14159265f;

    inline float clamp(float v, float lo, float hi) {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    // one step from cur toward target, at most maxStep
    inline float approach(float cur, float target, float maxStep) {
        if (target > cur + maxStep)
            return cur + maxStep;
        if (target < cur - maxStep)
            return cur - maxStep;
        return target;
    }

    // a for u = 0, b for u = 1
    inline float mix(float a, float b, float u) {
        return a + (b - a) * u;
    }

    // 0..1 with smooth start and end
    inline float smoothstep(float u) {
        u = clamp(u, 0, 1);
        return u * u * (3 - 2 * u);
    }

}

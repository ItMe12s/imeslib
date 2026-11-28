#include "imes.imeslib/math.glsl"

// Styles
const int EASE_LINEAR = 0;
const int EASE_SINE = 1;
const int EASE_BACK = 2;
const int EASE_QUAD = 3;
const int EASE_QUART = 4;
const int EASE_QUINT = 5;
const int EASE_BOUNCE = 6;
const int EASE_ELASTIC = 7;
const int EASE_EXPONENTIAL = 8;
const int EASE_CIRCULAR = 9;
const int EASE_CUBIC = 10;

// Directions
const int EASE_IN = 0;
const int EASE_OUT = 1;
const int EASE_IN_OUT = 2;

// Curves
float easeBounceOut(float t) {
    if (t < 1.0 / 2.75) return 7.5625 * t * t;
    if (t < 2.0 / 2.75) {
        float x = t - 1.5 / 2.75;
        return 7.5625 * x * x + 0.75;
    }
    if (t < 2.5 / 2.75) {
        float x = t - 2.25 / 2.75;
        return 7.5625 * x * x + 0.9375;
    }
    float x = t - 2.625 / 2.75;
    return 7.5625 * x * x + 0.984375;
}

float easeInCurve(int style, float t) {
    if (style == EASE_SINE) return 1.0 - cos(t * PI / 2.0);
    if (style == EASE_QUAD) return t * t;
    if (style == EASE_CUBIC) return t * t * t;
    if (style == EASE_QUART) return pow(t, 4.0);
    if (style == EASE_QUINT) return pow(t, 5.0);
    if (style == EASE_EXPONENTIAL) return t == 0.0 ? 0.0 : exp2(10.0 * (t - 1.0));
    if (style == EASE_CIRCULAR) return 1.0 - sqrt(1.0 - t * t);
    if (style == EASE_BACK) return t * t * ((1.70158 + 1.0) * t - 1.70158);
    if (style == EASE_ELASTIC) {
        if (t == 0.0 || t == 1.0) return t;
        return exp2(10.0 * (t - 1.0)) * cos(6.5 * PI * (1.0 - t));
    }
    if (style == EASE_BOUNCE) return 1.0 - easeBounceOut(1.0 - t);
    return t;
}

// Ease
float ease(int style, int direction, float t) {
    if (direction == EASE_IN) return easeInCurve(style, t);
    if (direction == EASE_OUT) return 1.0 - easeInCurve(style, 1.0 - t);
    if (direction == EASE_IN_OUT) {
        if (t < 0.5) return easeInCurve(style, 2.0 * t) / 2.0;
        return 1.0 - easeInCurve(style, 2.0 * (1.0 - t)) / 2.0;
    }
    return t;
}

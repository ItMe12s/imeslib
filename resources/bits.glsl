// Operands are whole floats in 0..16777215 (2^24 - 1),
// exact only under highp mediump caps bit ops at about 2^11
// unpack16 needs nearest sampling, linear filtering blends hi and lo

float bitAnd(float a, float b) {
    float r = 0.0;
    float p = 1.0;
    for (int i = 0; i < 24; i++) {
        float la = a - 2.0 * floor(a * 0.5);
        float lb = b - 2.0 * floor(b * 0.5);
        r += la * lb * p;
        a = floor(a * 0.5);
        b = floor(b * 0.5);
        p *= 2.0;
        if (a < 0.5 && b < 0.5) break;
    }
    return r;
}

float bitOr(float a, float b) {
    float r = 0.0;
    float p = 1.0;
    for (int i = 0; i < 24; i++) {
        float la = a - 2.0 * floor(a * 0.5);
        float lb = b - 2.0 * floor(b * 0.5);
        r += max(la, lb) * p;
        a = floor(a * 0.5);
        b = floor(b * 0.5);
        p *= 2.0;
        if (a < 0.5 && b < 0.5) break;
    }
    return r;
}

float bitXor(float a, float b) {
    float r = 0.0;
    float p = 1.0;
    for (int i = 0; i < 24; i++) {
        float la = a - 2.0 * floor(a * 0.5);
        float lb = b - 2.0 * floor(b * 0.5);
        r += abs(la - lb) * p;
        a = floor(a * 0.5);
        b = floor(b * 0.5);
        p *= 2.0;
        if (a < 0.5 && b < 0.5) break;
    }
    return r;
}

float bitShl(float a, float n) {
    float p = 1.0;
    for (int i = 0; i < 24; i++) {
        if (float(i) >= n) break;
        p *= 2.0;
    }
    return mod(a * p, 16777216.0);
}

float bitShr(float a, float n) {
    float p = 1.0;
    for (int i = 0; i < 24; i++) {
        if (float(i) >= n) break;
        p *= 2.0;
    }
    return floor(a / p);
}

float bitAt(float a, float i) {
    float b = bitShr(a, i);
    return b - 2.0 * floor(b * 0.5);
}

vec2 pack16(float v) {
    float x = floor(clamp(v, 0.0, 1.0) * 65535.0 + 0.5);
    float hi = floor(x / 256.0);
    float lo = x - hi * 256.0;
    return vec2(hi, lo) / 255.0;
}

float unpack16(vec2 c) {
    return (floor(c.x * 255.0 + 0.5) * 256.0 + floor(c.y * 255.0 + 0.5)) / 65535.0;
}

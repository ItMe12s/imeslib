#include "imes.imeslib/hash.glsl"

const int FBM_OCTAVES = 8;

float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 u = fract(p);
    u = u * u * (3.0 - 2.0 * u);
    float a = mix(hash12(i), hash12(i + vec2(1.0, 0.0)), u.x);
    float b = mix(hash12(i + vec2(0.0, 1.0)), hash12(i + vec2(1.0, 1.0)), u.x);
    return mix(a, b, u.y);
}

float valueNoiseTile(vec2 p, vec2 period) {
    vec2 i = floor(p);
    vec2 u = fract(p);
    u = u * u * (3.0 - 2.0 * u);
    vec2 a = mod(i, period);
    vec2 b = mod(i + 1.0, period);
    float x0 = mix(hash12(a), hash12(vec2(b.x, a.y)), u.x);
    float x1 = mix(hash12(vec2(a.x, b.y)), hash12(b), u.x);
    return mix(x0, x1, u.y);
}

float fbm(vec2 p, float octaves) {
    float sum = 0.0;
    float norm = 0.0;
    float amp = 0.5;
    for (int i = 0; i < FBM_OCTAVES; i++) {
        float w = clamp(octaves - float(i), 0.0, 1.0);
        if (w <= 0.0) break;
        sum += amp * w * valueNoise(p);
        norm += amp * w;
        p = p * 2.03 + vec2(17.1, 31.7);
        amp *= 0.5;
    }
    return sum / max(norm, 0.0001);
}

vec2 domainWarp(vec2 p, float strength, float octaves) {
    vec2 q = vec2(fbm(p, octaves), fbm(p + vec2(5.2, 1.3), octaves));
    return p + (q - 0.5) * 2.0 * strength;
}

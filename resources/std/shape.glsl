#include "imes.imeslib/sdf.glsl"

float fill(float d, float aa) {
    float w = max(aa, 0.00001);
    return 1.0 - smoothstep(-w, w, d);
}

float stroke(float d, float width, float aa) {
    return fill(abs(d) - 0.5 * width, aa);
}

float glowInv(float d, float k, float aa) {
    return (1.0 - fill(d, aa)) / (1.0 + k * max(d, 0.0));
}

float glowExp(float d, float k, float aa) {
    return (1.0 - fill(d, aa)) * exp(-k * max(d, 0.0));
}

float dropShadow(float dOffset, float blur, float aa) {
    return fill(dOffset, max(blur, aa));
}

float innerShadow(float d, float dOffset, float blur, float aa) {
    return fill(d, aa) * (1.0 - fill(dOffset, max(blur, aa)));
}

float dashRing(vec2 p, float r, float width, float count, float duty, float aa) {
    float l = max(length(p), 0.00001);
    float turn = fract(angleOf(p) / 6.28318530718 * count);
    float along = (abs(turn - 0.5) - 0.5 * duty) * 6.28318530718 * l / count;
    return fill(max(abs(l - r) - 0.5 * width, along), aa);
}

vec4 over(vec4 src, vec4 dst) {
    return src + dst * (1.0 - src.a);
}

#include "imes.imeslib/math.glsl"

const float HALFTONE_RADIUS = 0.564;

float lumaAt(vec2 p) {
    return dot(texture2D(u_scene, p).rgb, LUMA);
}

vec2 sobelAt(vec2 uv, vec2 o) {
    float tl = lumaAt(uv + vec2(-o.x, o.y));
    float t = lumaAt(uv + vec2(0.0, o.y));
    float tr = lumaAt(uv + o);
    float le = lumaAt(uv + vec2(-o.x, 0.0));
    float ri = lumaAt(uv + vec2(o.x, 0.0));
    float bl = lumaAt(uv - o);
    float b = lumaAt(uv + vec2(0.0, -o.y));
    float br = lumaAt(uv + vec2(o.x, -o.y));
    return vec2((tr + 2.0 * ri + br) - (tl + 2.0 * le + bl), (tl + 2.0 * t + tr) - (bl + 2.0 * b + br));
}

float halftoneDot(vec2 q, float tone, float w) {
    return 1.0 - smoothstep(-w, w, length(fract(q) - 0.5) - sqrt(tone) * HALFTONE_RADIUS);
}

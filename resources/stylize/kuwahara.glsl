#include "imes.imeslib/color.glsl"

uniform float spread;

const int KERNEL = 3;
const float KERNEL_AREA = 9.0;
const float FAR_VARIANCE = 1000000.0;

void quadrant(vec2 uv, vec2 dir, inout vec4 best, inout float bestVar) {
    vec4 sum = vec4(0.0);
    float l1 = 0.0;
    float l2 = 0.0;
    vec2 stride = dir * spread * u_px * u_sceneTexel;
    for (int i = 0; i < KERNEL; i++) {
        for (int j = 0; j < KERNEL; j++) {
            vec4 c = texture2D(u_scene, uv + vec2(float(i), float(j)) * stride);
            float l = luma(c.rgb);
            sum += c;
            l1 += l;
            l2 += l * l;
        }
    }
    l1 /= KERNEL_AREA;
    float v = max(l2 / KERNEL_AREA - l1 * l1, 0.0);
    if (v < bestVar) {
        bestVar = v;
        best = sum / KERNEL_AREA;
    }
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 best = vec4(0.0);
    float bestVar = FAR_VARIANCE;
    quadrant(uv, vec2(1.0, 1.0), best, bestVar);
    quadrant(uv, vec2(-1.0, 1.0), best, bestVar);
    quadrant(uv, vec2(1.0, -1.0), best, bestVar);
    quadrant(uv, vec2(-1.0, -1.0), best, bestVar);
    return straightAlpha(best);
}

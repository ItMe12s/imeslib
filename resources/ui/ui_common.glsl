#include "imes.imeslib/shape.glsl"

vec2 uiPos(vec2 uv) {
    return (uv - 0.5) * u_resolution;
}

vec2 uiHalf(float inset) {
    return 0.5 * u_resolution - vec2(inset * u_px);
}

float uiBoxDist(vec2 uv, float inset, float radius) {
    vec2 hb = uiHalf(inset);
    return sdRoundBox(uiPos(uv), hb, clamp(radius * u_px, 0.0, min(hb.x, hb.y)));
}

vec4 uiOver(vec4 src, vec4 dst) {
    float a = src.a + dst.a * (1.0 - src.a);
    return vec4((src.rgb * src.a + dst.rgb * dst.a * (1.0 - src.a)) / max(a, 0.0001), a);
}

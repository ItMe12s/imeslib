#include "imes.imeslib/color.glsl"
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

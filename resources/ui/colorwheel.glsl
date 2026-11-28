#include "imes.imeslib/ui_common.glsl"

uniform int mode;
uniform float hue;
uniform vec2 marker;
uniform float thickness;
uniform float inset;

const float MARKER_RADIUS = 7.0;
const float MARKER_OUTER = 4.0;
const float MARKER_INNER = 2.0;
const float SQUARE_CORNER = 2.0;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uiPos(uv);
    vec2 hb = uiHalf(inset);
    float r = min(hb.x, hb.y);
    float th = thickness * u_px;
    float len = length(p);
    float h = fract(angleOf(p) / TAU);
    vec4 c = vec4(0.0);
    if (mode == 0) {
        c = vec4(hsv2rgb(vec3(h, 1.0, 1.0)), fill(abs(len - (r - 0.5 * th)) - 0.5 * th, 1.0));
    }
    else if (mode == 1) {
        c = vec4(hsv2rgb(vec3(h, clamp(len / r, 0.0, 1.0), 1.0)), fill(len - r, 1.0));
    }
    else {
        float s = (r - th) * SQRT1_2;
        vec2 q = clamp(p / max(s, 1.0) * 0.5 + 0.5, 0.0, 1.0);
        c = vec4(
            hsv2rgb(vec3(fract(hue / 360.0), q.x, q.y)),
            fill(sdRoundBox(p, vec2(s), SQUARE_CORNER * u_px), 1.0)
        );
    }
    vec4 outc = overStraight(c, scene);
    if (marker.x >= 0.0 && marker.y >= 0.0) {
        float dm = length(p - (marker - 0.5) * u_resolution) - MARKER_RADIUS * u_px;
        outc = overStraight(vec4(0.0, 0.0, 0.0, stroke(dm, MARKER_OUTER * u_px, 1.0)), outc);
        outc = overStraight(vec4(1.0, 1.0, 1.0, stroke(dm, MARKER_INNER * u_px, 1.0)), outc);
    }
    return outc;
}

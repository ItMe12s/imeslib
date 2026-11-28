#include "imes.imeslib/ui_common.glsl"
#include "imes.imeslib/color.glsl"

uniform int mode;
uniform float hue;
uniform vec2 marker;
uniform float thickness;
uniform float inset;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uiPos(uv);
    vec2 hb = uiHalf(inset);
    float r = min(hb.x, hb.y);
    float th = thickness * u_px;
    float len = length(p);
    float h = fract(angleOf(p) / 6.28318530718);
    vec4 c = vec4(0.0);
    if (mode == 0) {
        c = vec4(hsv2rgb(vec3(h, 1.0, 1.0)), fill(abs(len - (r - 0.5 * th)) - 0.5 * th, 1.0));
    } else if (mode == 1) {
        c = vec4(hsv2rgb(vec3(h, clamp(len / r, 0.0, 1.0), 1.0)), fill(len - r, 1.0));
    } else {
        float s = (r - th) * 0.7071;
        vec2 q = clamp(p / max(s, 1.0) * 0.5 + 0.5, 0.0, 1.0);
        c = vec4(hsv2rgb(vec3(fract(hue / 360.0), q.x, q.y)), fill(sdRoundBox(p, vec2(s), 2.0 * u_px), 1.0));
    }
    vec4 outc = uiOver(c, scene);
    if (marker.x >= 0.0 && marker.y >= 0.0) {
        float dm = length(p - (marker - 0.5) * u_resolution) - 7.0 * u_px;
        outc = uiOver(vec4(0.0, 0.0, 0.0, stroke(dm, 4.0 * u_px, 1.0)), outc);
        outc = uiOver(vec4(1.0, 1.0, 1.0, stroke(dm, 2.0 * u_px, 1.0)), outc);
    }
    return outc;
}

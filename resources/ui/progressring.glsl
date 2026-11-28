#include "imes.imeslib/ui_common.glsl"

uniform float progress;
uniform float thickness;
uniform float startangle;
uniform vec4 trackcolor;
uniform vec4 fillcolor;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uiPos(uv);
    float th = thickness * u_px;
    float r = min(u_resolution.x, u_resolution.y) * 0.5 - 0.5 * th;
    float s0 = radians(startangle);
    float pa = clamp(progress, 0.0, 1.0) * 6.28318530718;
    float t = mod(s0 - angleOf(p), 6.28318530718);
    float ring = abs(length(p) - r);
    vec2 e0 = r * vec2(cos(s0), sin(s0));
    vec2 e1 = r * vec2(cos(s0 - pa), sin(s0 - pa));
    float da = t <= pa ? ring : min(length(p - e0), length(p - e1));
    float track = fill(ring - 0.5 * th, 1.0);
    float bar = fill(da - 0.5 * th, 1.0) * step(0.0001, progress);
    vec4 base = uiOver(vec4(trackcolor.rgb, trackcolor.a * track), scene);
    return uiOver(vec4(fillcolor.rgb, fillcolor.a * bar), base);
}

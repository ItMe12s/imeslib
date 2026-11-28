#include "imes.imeslib/color.glsl"
#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sdf.glsl"
#include "imes.imeslib/stylize_common.glsl"

uniform float spikes;
uniform float inner;
uniform float outer;
uniform float jitter;
uniform vec4 fillcolor;
uniform vec4 outlinecolor;
uniform float outline;
uniform float dots;
uniform float fps;
uniform float amount;

const float DOT_ANGLE = PI * 0.25;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution;
    float r = length(p);
    float inr = inner * u_px;
    float outr = outer * u_px;
    float ol = outline * u_px;
    float n = max(floor(spikes), 3.0);
    float t = angleOf(p) / TAU + 0.5;
    float idx = mod(floor(t * n), n);
    float f = floor(u_time * max(fps, 0.0001));
    float h = hash12(vec2(idx, f));
    float tip = max(outr * (1.0 - jitter * h), inr + 1.0);
    float tri = 1.0 - abs(2.0 * fract(t * n) - 1.0);
    float rad = mix(inr, tip, tri);
    float slope = (tip - inr) * 2.0 * n / TAU / max(r, 1.0);
    float d = (r - rad) / sqrt(1.0 + slope * slope);
    float body = 1.0 - smoothstep(-0.75, 0.75, d + ol);
    float edge = 1.0 - smoothstep(-0.75, 0.75, d);
    vec3 rgb = mix(outlinecolor.rgb, fillcolor.rgb, body);
    if (dots > 1.0) {
        float cell = dots * u_px;
        vec2 q = (rot2(DOT_ANGLE) * p) / cell;
        float tone = smoothstep(inr, max(outr, inr + 1.0), r);
        float dm = halftoneDot(q, tone, 1.0 / cell);
        rgb = mix(rgb, outlinecolor.rgb, dm * body * 0.9);
    }
    float m = edge * mix(outlinecolor.a, fillcolor.a, body) * clamp(amount, 0.0, 1.0);
    return overStraight(vec4(rgb, m), scene);
}

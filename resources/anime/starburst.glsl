#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sdf.glsl"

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

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution;
    float r = length(p);
    float inr = inner * u_px;
    float outr = outer * u_px;
    float ol = outline * u_px;
    float n = max(floor(spikes), 3.0);
    float t = angleOf(p) / 6.28318530718 + 0.5;
    float idx = mod(floor(t * n), n);
    float f = floor(u_time * max(fps, 0.0001));
    float h = hash12(vec2(idx, f));
    float tip = max(outr * (1.0 - jitter * h), inr + 1.0);
    float tri = 1.0 - abs(2.0 * fract(t * n) - 1.0);
    float rad = mix(inr, tip, tri);
    float slope = (tip - inr) * 2.0 * n / 6.28318530718 / max(r, 1.0);
    float d = (r - rad) / sqrt(1.0 + slope * slope);
    float body = 1.0 - smoothstep(-0.75, 0.75, d + ol);
    float edge = 1.0 - smoothstep(-0.75, 0.75, d);
    vec3 rgb = mix(outlinecolor.rgb, fillcolor.rgb, body);
    if (dots > 1.0) {
        float cell = dots * u_px;
        vec2 q = (rot2(0.78539816) * p) / cell;
        float tone = smoothstep(inr, max(outr, inr + 1.0), r);
        float dr = sqrt(tone) * 0.564;
        float dm = 1.0 - smoothstep(dr - 1.0 / cell, dr + 1.0 / cell, length(fract(q) - 0.5));
        rgb = mix(rgb, outlinecolor.rgb, dm * body * 0.9);
    }
    float m = edge * mix(outlinecolor.a, fillcolor.a, body) * clamp(amount, 0.0, 1.0);
    float a = scene.a + m * (1.0 - scene.a);
    vec3 res = (scene.rgb * scene.a * (1.0 - m) + rgb * m) / max(a, 0.0001);
    return vec4(res, a);
}

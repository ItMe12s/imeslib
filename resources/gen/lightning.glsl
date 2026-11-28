#include "imes.imeslib/fbm.glsl"

uniform vec2 target;
uniform float jagged;
uniform float width;
uniform float glow;
uniform float fps;
uniform vec4 color;
uniform vec4 corecolor;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution / u_px;
    vec2 a = u_anchor * u_resolution / u_px;
    vec2 ab = target * u_resolution / u_px - a;
    float len = max(length(ab), 1.0);
    vec2 e = ab / len;
    vec2 rp = p - a;
    float s = dot(rp, e);
    float nn = dot(rp, vec2(-e.y, e.x));
    float f = floor(u_time * max(fps, 0.0001));
    float u = clamp(s / len, 0.0, 1.0);
    float env = smoothstep(0.0, 0.12, u) * smoothstep(1.0, 0.88, u);
    float disp = (fbm(vec2(u * len / 180.0, f * 7.13), 4.0) - 0.5) * 2.0 * jagged * env;
    float d = length(vec2(nn - disp, s - clamp(s, 0.0, len)));
    float aa = 1.0 / u_px;
    float core = 1.0 - smoothstep(0.5 * width - aa, 0.5 * width + aa, d);
    float halo = exp(-d / max(glow * 0.25, 1.0)) * 0.6;
    float flick = 0.7 + 0.3 * hash11(f);
    vec3 rgb = (color.rgb * halo + corecolor.rgb * core) * flick;
    return vec4(scene.rgb + rgb * color.a * amount, scene.a);
}

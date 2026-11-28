#include "imes.imeslib/fbm.glsl"

uniform vec2 target;
uniform float bow;
uniform float jagged;
uniform float width;
uniform float glow;
uniform float speed;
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
    float u = clamp(s / len, 0.0, 1.0);
    float env = smoothstep(0.0, 0.1, u) * smoothstep(1.0, 0.9, u);
    float t = u_time * speed;
    float aa = 1.0 / u_px;
    float core = 0.0;
    float halo = 0.0;
    for (int i = 0; i < 2; i++) {
        float o = float(i);
        float swing = bow * (0.6 + 0.4 * sin(t * 1.3 + o * 2.1)) * sin(3.14159265359 * u) * (1.0 - 2.0 * o);
        float jag = (fbm(vec2(u * len / 120.0 + o * 9.1, t), 3.0) - 0.5) * 2.0 * jagged * env;
        float d = length(vec2(nn - swing - jag, s - clamp(s, 0.0, len)));
        core += (1.0 - smoothstep(0.5 * width - aa, 0.5 * width + aa, d)) * (1.0 - 0.3 * o);
        halo += exp(-d / max(glow * 0.25, 1.0)) * 0.4;
    }
    vec3 rgb = color.rgb * halo + corecolor.rgb * min(core, 1.0);
    return vec4(scene.rgb + rgb * color.a * amount, scene.a);
}

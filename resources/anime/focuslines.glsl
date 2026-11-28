#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sdf.glsl"

uniform float count;
uniform float inner;
uniform float thickness;
uniform float jitter;
uniform vec4 color;
uniform float fps;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution;
    float r = length(p);
    float inn = inner * u_px;
    float n = max(floor(count), 3.0);
    float t = angleOf(p) / 6.28318530718 + 0.5;
    float idx = floor(t * n);
    float x = fract(t * n) - 0.5;
    float f = floor(u_time * max(fps, 0.0001));
    float h1 = hash12(vec2(mod(idx, n), f));
    float h2 = hash12(vec2(mod(idx, n) + 17.3, f + 3.1));
    float start = inn * (1.0 + jitter * 1.5 * h1);
    float grow = smoothstep(inn, inn + 0.5 * length(u_resolution), r);
    float w = thickness * (0.25 + 0.75 * grow) * (1.0 - jitter * 0.8 * h2);
    float aa = n / (6.28318530718 * max(r, 1.0));
    float m = 1.0 - smoothstep(0.5 * w - aa, 0.5 * w + aa, abs(x));
    m *= smoothstep(start - 1.0, start + 1.0, r);
    m *= clamp(amount, 0.0, 1.0) * color.a;
    float a = scene.a + m * (1.0 - scene.a);
    vec3 rgb = (scene.rgb * scene.a * (1.0 - m) + color.rgb * m) / max(a, 0.0001);
    return vec4(rgb, a);
}

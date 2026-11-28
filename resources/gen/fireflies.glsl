#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform int layers;
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = uv * u_resolution / u_resolution.y * density;
    float sz = min(size * density / 1080.0, 0.12);
    float t = u_time * speed;
    float m = 0.0;
    for (int i = 0; i < 3; i++) {
        if (i >= layers) break;
        float k = 1.0 + 0.7 * float(i);
        vec2 q = base * k + float(i) * vec2(11.3, 5.7);
        vec2 id = floor(q);
        vec2 h = hash22(id);
        vec2 c = 0.5 + 0.2 * sin(vec2(t * (0.3 + 0.4 * h.x), t * (0.3 + 0.4 * h.y)) + h * 6.28318530718 + vec2(0.0, 1.7));
        vec2 dd = fract(q) - c;
        float r2 = sz * sz;
        float blink = 0.5 + 0.5 * sin(t * (0.6 + h.y) + hash12(id + vec2(3.1, 8.7)) * 6.28318530718);
        float g = exp(-2.0 * dot(dd, dd) / r2) + 0.6 * exp(-20.0 * dot(dd, dd) / r2);
        m += g * blink * blink * blink * (1.0 - 0.3 * float(i));
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

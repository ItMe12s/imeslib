#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform int layers;
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = uv * u_resolution / u_resolution.y * density;
    float sz = min(size * density / 1080.0, 0.18);
    float m = 0.0;
    for (int i = 0; i < 3; i++) {
        if (i >= layers) break;
        float k = 1.0 + 0.7 * float(i);
        vec2 q = base * k + float(i) * vec2(11.3, 5.7);
        vec2 id = floor(q);
        vec2 h = hash22(id);
        float tw = pow(max(0.0, sin(u_time * speed * (1.0 + 2.0 * h.y) + h.x * 6.28318530718)), 6.0);
        vec2 f = abs(fract(q) - (0.5 + (h - 0.5) * 0.6)) / max(sz * tw, 0.0001);
        float s = sqrt(f.x) + sqrt(f.y);
        m += (1.0 - smoothstep(0.6, 1.0, s)) * tw * (1.0 - 0.3 * float(i));
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float direction;
uniform int layers;
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = uv * u_resolution / u_resolution.y * density;
    float aa = density / u_resolution.y;
    float sz = min(size * density / 1080.0, 0.12);
    float a = radians(direction);
    vec2 vel = vec2(cos(a), sin(a)) * 0.4;
    float t = u_time * speed * 0.5;
    float m = 0.0;
    for (int i = 0; i < 3; i++) {
        if (i >= layers) break;
        float k = 1.0 + 0.7 * float(i);
        vec2 q = base * k + float(i) * vec2(11.3, 5.7);
        float flicker = 0.7 + 0.3 * sin(t * 18.0 + hash12(floor(q)) * 6.28318530718);
        m += particle(q, vel, t, sz, aa * k) * flicker * (1.0 - 0.3 * float(i));
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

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
    vec2 vel = vec2(cos(a), sin(a)) * 0.3;
    float m = 0.0;
    for (int i = 0; i < 3; i++) {
        if (i >= layers) break;
        float k = 1.0 + 0.7 * float(i);
        vec2 q = base * k + float(i) * vec2(11.3, 5.7);
        m += particle(q, vel, u_time * speed * 0.3, sz, aa * k * 2.0) * (1.0 - 0.25 * float(i));
    }
    return vec4(mix(scene.rgb, color.rgb, min(m, 1.0) * color.a * amount), scene.a);
}

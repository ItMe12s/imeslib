#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float direction;
uniform int layers;
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = rot2(-radians(direction)) * (uv * u_resolution / u_resolution.y * density);
    base.x *= 0.35;
    float aa = density / u_resolution.y;
    float sz = min(size * density / 1080.0, 0.1);
    float m = 0.0;
    for (int i = 0; i < 3; i++) {
        if (i >= layers) break;
        float k = 1.0 + 0.7 * float(i);
        vec2 q = base * k + float(i) * vec2(11.3, 5.7);
        m += particle(q, vec2(0.4, 0.0), u_time * speed * 2.0, sz, aa * k) * (1.0 - 0.3 * float(i));
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

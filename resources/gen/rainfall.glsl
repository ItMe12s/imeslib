#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float direction;
uniform int layers;
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = rot2(radians(270.0 - direction)) * (uv * u_resolution / u_resolution.y * density);
    base.y *= 0.1;
    float aa = density / u_resolution.y;
    float sz = min(size * density / 1080.0, 0.1);
    float m = 0.0;
    for (int i = 0; i < 3; i++) {
        if (i >= layers) break;
        float k = 1.0 + 0.7 * float(i);
        vec2 q = base * k + float(i) * vec2(11.3, 5.7);
        m += particle(q, vec2(0.0, -0.4), u_time * speed * 1.5, sz, aa * k) * (1.0 - 0.3 * float(i));
    }
    return vec4(mix(scene.rgb, color.rgb, min(m, 1.0) * color.a * amount), scene.a);
}

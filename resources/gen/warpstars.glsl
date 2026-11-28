#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform int layers;
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_resolution.y * density;
    float aa = density / u_resolution.y;
    float m = 0.0;
    for (int i = 0; i < 4; i++) {
        if (i >= layers) break;
        float z = fract(u_time * speed * 0.2 + float(i) * 0.25);
        float k = mix(30.0, 1.0, z);
        vec2 q = p * k + float(i) * vec2(7.3, 3.1);
        m += particle(q, vec2(0.0), 0.0, 0.1 * size, aa * k) * 4.0 * z * (1.0 - z);
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

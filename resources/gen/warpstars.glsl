#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform int layers;
uniform vec4 color;
uniform float amount;

const int MAX_LAYERS = 4;
const float NEAR_SCALE = 30.0;
const float TIME_SCALE = 0.2;
const float PEAK_GAIN = 4.0;
const vec2 LAYER_SHIFT = vec2(7.3, 3.1);

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_resolution.y * density;
    float aa = density / u_resolution.y;
    float m = 0.0;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (i >= layers) break;
        float z = fract(u_time * speed * TIME_SCALE + float(i) / float(MAX_LAYERS));
        float k = mix(NEAR_SCALE, 1.0, z);
        vec2 q = p * k + float(i) * LAYER_SHIFT;
        m += particle(q, vec2(0.0), 0.0, 0.1 * size, aa * k) * PEAK_GAIN * z * (1.0 - z);
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

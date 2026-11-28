#include "imes.imeslib/gen_common.glsl"
#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform int layers;
uniform vec4 color;
uniform float amount;

const float MAX_SIZE = 0.12;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = layerBase(uv, density);
    float sz = spriteSize(size, density, MAX_SIZE);
    float t = u_time * speed;
    float m = 0.0;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (i >= layers) break;
        float k;
        vec2 q = layerCoord(base, i, k);
        vec2 id = floor(q);
        vec2 h = hash22(id);
        vec2 c = 0.5 +
            0.2 * sin(vec2(t * (0.3 + 0.4 * h.x), t * (0.3 + 0.4 * h.y)) + h * TAU + vec2(0.0, 1.7));
        vec2 dd = fract(q) - c;
        float blink = 0.5 + 0.5 * sin(t * (0.6 + h.y) + hash12(id + vec2(3.1, 8.7)) * TAU);
        float d2 = dot(dd, dd) / (sz * sz);
        float g = exp(-2.0 * d2) + 0.6 * exp(-20.0 * d2);
        m += g * blink * blink * blink * layerFade(i);
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

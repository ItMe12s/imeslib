#include "imes.imeslib/gen_common.glsl"
#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform int layers;
uniform vec4 color;
uniform float amount;

const float MAX_SIZE = 0.2;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = layerBase(uv, density);
    float aa = layerAA(density);
    float sz = spriteSize(size, density, MAX_SIZE);
    float m = 0.0;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (i >= layers) break;
        float k;
        vec2 q = layerCoord(base, i, k);
        vec2 id = floor(q);
        vec2 h = hash22(id);
        float r = sz * (0.4 + 0.6 * hash12(id + vec2(3.1, 8.7)));
        float tw = 0.65 + 0.35 * sin(u_time * speed * (1.5 + 3.0 * h.y) + h.x * TAU);
        float on = step(0.4, hash12(id + vec2(9.2, 1.3)));
        m += fill(length(fract(q) - (0.5 + (h - 0.5) * 0.6)) - r, aa * k) * tw * on * layerFade(i);
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

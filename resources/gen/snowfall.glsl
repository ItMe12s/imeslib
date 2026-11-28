#include "imes.imeslib/gen_common.glsl"
#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float direction;
uniform int layers;
uniform vec4 color;
uniform float amount;

const float LAYER_FADE_SNOW = 0.25;
const float MAX_SIZE = 0.12;
const float DRIFT = 0.3;
const float TIME_SCALE = 0.3;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = layerBase(uv, density);
    float aa = layerAA(density);
    float sz = spriteSize(size, density, MAX_SIZE);
    float a = radians(direction);
    vec2 vel = vec2(cos(a), sin(a)) * DRIFT;
    float m = 0.0;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (i >= layers) break;
        float k;
        vec2 q = layerCoord(base, i, k);
        m += particle(q, vel, u_time * speed * TIME_SCALE, sz, aa * k * 2.0) *
            (1.0 - LAYER_FADE_SNOW * float(i));
    }
    return vec4(mix(scene.rgb, color.rgb, min(m, 1.0) * color.a * amount), scene.a);
}

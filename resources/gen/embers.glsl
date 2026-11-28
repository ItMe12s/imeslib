#include "imes.imeslib/gen_common.glsl"
#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float direction;
uniform int layers;
uniform vec4 color;
uniform float amount;

const float MAX_SIZE = 0.12;
const float DRIFT = 0.4;
const float TIME_SCALE = 0.5;
const float FLICKER_RATE = 18.0;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = layerBase(uv, density);
    float aa = layerAA(density);
    float sz = spriteSize(size, density, MAX_SIZE);
    float a = radians(direction);
    vec2 vel = vec2(cos(a), sin(a)) * DRIFT;
    float t = u_time * speed * TIME_SCALE;
    float m = 0.0;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (i >= layers) break;
        float k;
        vec2 q = layerCoord(base, i, k);
        float flicker = 0.7 + 0.3 * sin(t * FLICKER_RATE + hash12(floor(q)) * TAU);
        m += particle(q, vel, t, sz, aa * k) * flicker * layerFade(i);
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

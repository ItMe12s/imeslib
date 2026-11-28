#include "imes.imeslib/gen_common.glsl"
#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float direction;
uniform int layers;
uniform vec4 color;
uniform float amount;

const float MAX_SIZE = 0.1;
const float DOWN_ANGLE = 270.0;
const float STRETCH = 0.1;
const vec2 VELOCITY = vec2(0.0, -0.4);
const float TIME_SCALE = 1.5;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = rot2(radians(DOWN_ANGLE - direction)) * (layerBase(uv, density));
    base.y *= STRETCH;
    float aa = layerAA(density);
    float sz = spriteSize(size, density, MAX_SIZE);
    float m = 0.0;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (i >= layers) break;
        float k;
        vec2 q = layerCoord(base, i, k);
        m += particle(q, VELOCITY, u_time * speed * TIME_SCALE, sz, aa * k) * layerFade(i);
    }
    return vec4(mix(scene.rgb, color.rgb, min(m, 1.0) * color.a * amount), scene.a);
}

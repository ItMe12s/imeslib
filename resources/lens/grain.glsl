#include "imes.imeslib/color.glsl"
#include "imes.imeslib/hash.glsl"

uniform float amount;
uniform float size;
uniform float speed;
uniform float lumaGrain;
uniform float colored;

const float SEED_WRAP = 997.0;
const float LUMA_FADE_START = 0.3;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 cell = floor(uv * u_resolution / (max(size, 0.1) * u_px));
    float seed = mod(floor(u_time * speed), SEED_WRAP);
    vec3 p = vec3(cell, seed);
    vec3 n = hash33(p) + hash33(p + vec3(13.7, 91.1, 5.3)) - 1.0;
    n = mix(vec3(n.x), n, colored);
    float w = mix(1.0, 1.0 - smoothstep(LUMA_FADE_START, 1.0, luma(scene.rgb)), lumaGrain);
    return vec4(scene.rgb + n * amount * w, scene.a);
}

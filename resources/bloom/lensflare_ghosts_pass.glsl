#include "imes.imeslib/bloom_common.glsl"

uniform float dispersal;
uniform float halo;
uniform float distortion;

const int GHOSTS = 5;
const float GHOST_POWER = 10.0;
const float HALO_POWER = 5.0;

vec3 fetch(vec2 uv, vec2 dir) {
    return vec3(
        texture2D(u_scene, uv - dir).r, texture2D(u_scene, uv).g, texture2D(u_scene, uv + dir).b
    );
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 aspect = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 flipped = vec2(1.0) - uv;
    vec2 toCenter = vec2(0.5) - flipped;
    vec2 away = normalize(toCenter * aspect + vec2(0.0001)) / aspect;
    vec2 dir = away * distortion;
    vec2 stepv = toCenter * dispersal;
    vec3 sum = vec3(0.0);
    for (int i = 0; i < GHOSTS; i++) {
        vec2 p = fract(flipped + stepv * float(i));
        float w = 1.0 - length(vec2(0.5) - p) * CORNER_SCALE;
        sum += fetch(p, dir) * pow(max(w, 0.0), GHOST_POWER);
    }
    vec2 q = fract(flipped + away * halo);
    float wr = 1.0 - length(vec2(0.5) - q) * CORNER_SCALE;
    sum += fetch(q, dir) * pow(max(wr, 0.0), HALO_POWER);
    return vec4(sum, 1.0);
}

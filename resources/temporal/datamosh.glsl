#include "imes.imeslib/hash.glsl"

uniform vec2 blocks;
uniform float rate;
uniform float drift;
uniform float chance;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    float t = mod(floor(u_time * rate), 512.0);
    vec2 key = floor(uv * blocks) + vec2(t * 1.3, t * 7.1);
    if (hash12(key) < 1.0 - chance) return scene;
    vec2 off = (hash22(key * 1.7 + vec2(3.0, 9.0)) - 0.5) * 2.0 * drift * u_px / u_resolution.y;
    return prevAt(clamp(uv + off / asp, 0.0, 1.0));
}

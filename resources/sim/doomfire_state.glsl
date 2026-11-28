#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sim_common.glsl"

uniform float rate;
uniform float cooling;
uniform float wind;
uniform int emitter;
uniform float radius;

vec4 effect(vec4 scene, vec2 uv) {
    float heat = floor(texture2D(u_prev, uv).r * DOOMFIRE_HEAT_MAX + 0.5);
    vec2 c = floor(uv * u_resolution);
    if (fract(u_time * rate) < u_delta * rate) {
        float t = mod(floor(u_time * rate), 1021.0);
        vec2 n = c + vec2(t * 13.13, t * 7.71);
        float dx = floor(hash12(n) * 3.0) - 1.0;
        if (hash12(n + vec2(91.7, 37.3)) < abs(wind)) dx -= sign(wind);
        float src = floor(
            texture2D(u_prev, uv + vec2(dx * u_texel.x, -u_texel.y)).r * DOOMFIRE_HEAT_MAX + 0.5
        );
        heat = max(src - (hash12(n + vec2(11.1, 53.3)) < cooling ? 1.0 : 0.0), 0.0);
    }
    if (emitter == 0) {
        if (c.y < 0.5) heat = DOOMFIRE_HEAT_MAX;
    }
    else if (emitter == 1) {
        if (c.y == floor(u_anchor.y * u_resolution.y)) heat = DOOMFIRE_HEAT_MAX;
    }
    else if (simAnchorDist(uv) < radius) heat = DOOMFIRE_HEAT_MAX;
    return vec4(heat / DOOMFIRE_HEAT_MAX, 0.0, 0.0, 1.0);
}

#include "imes.imeslib/fbm.glsl"

uniform float strength;
uniform float scale;
uniform float speed;
uniform int mask;
uniform float radius;

const float DETAIL_SCALE = 2.03;
const float DETAIL_MIX = 1.0 / 3.0;

float haze(vec2 q) {
    return mix(valueNoise(q), valueNoise(q * DETAIL_SCALE + vec2(17.1, 31.7)), DETAIL_MIX);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 q = uv * asp * scale - vec2(0.0, u_time * speed);
    vec2 n = vec2(haze(q), haze(q + vec2(31.7, 11.3))) - 0.5;
    float m = 1.0;
    if (mask == 1) m = 1.0 - uv.y;
    else if (mask == 2)
        m = 1.0 - smoothstep(0.0, radius * u_px / u_resolution.y, length((uv - u_anchor) * asp));
    vec2 off = n * vec2(2.0, 1.0) * strength * u_px / u_resolution.y * m;
    return sceneAt(uv + off / asp);
}

#include "imes.imeslib/fbm.glsl"

uniform float trauma;
uniform float offset;
uniform float angle;
uniform float frequency;
uniform int edge;
uniform float chroma;

const float TIME_WRAP = 4096.0;
const vec3 SEEDS = vec3(1.7, 8.3, 15.9);

float sn(float t, float seed) {
    return valueNoise(vec2(t, seed)) * 2.0 - 1.0;
}

vec4 effect(vec4 scene, vec2 uv) {
    float aspect = u_resolution.x / u_resolution.y;
    vec2 asp = vec2(aspect, 1.0);
    float shake = trauma * trauma;
    float t = mod(u_time * frequency, TIME_WRAP);
    vec2 n = vec2(sn(t, SEEDS.x), sn(t, SEEDS.y));
    vec2 off = n * offset * u_px / u_resolution.y * shake;
    float rot = radians(angle) * shake * sn(t, SEEDS.z);
    vec2 p = (uv - 0.5) * asp;
    if (edge == 2) {
        float z =
            1.0 + abs(off.x) / (0.5 * aspect) + abs(off.y) / 0.5 + abs(rot) * 0.5 * (aspect + 1.0);
        p /= z;
    }
    float c = cos(rot);
    float s = sin(rot);
    p = vec2(c * p.x - s * p.y, s * p.x + c * p.y) + off;
    vec2 q = 0.5 + p / asp;
    if (edge == 1) q = abs(mod(q + 1.0, 2.0) - 1.0);
    q = clamp(q, 0.0, 1.0);
    if (chroma > 0.0) {
        vec2 dir = n / max(length(n), 0.0001);
        vec2 sp = dir * chroma * u_px / u_resolution.y * shake / asp;
        vec4 tr = texture2D(u_scene, clamp(q + sp, 0.0, 1.0));
        vec4 tg = texture2D(u_scene, q);
        vec4 tb = texture2D(u_scene, clamp(q - sp, 0.0, 1.0));
        return straightAlpha(vec4(tr.r, tg.g, tb.b, tg.a));
    }
    return sceneAt(q);
}

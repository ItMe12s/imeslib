#include "imes.imeslib/hash.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float refraction;

const float CELL_ASPECT = 1.5;
const float DROP_TOP = 0.74;
const float SPECULAR_GAIN = 0.15;

vec3 drops(vec2 p, float cell, float seed) {
    vec2 cs = vec2(cell, cell * CELL_ASPECT);
    vec2 g = p / cs;
    vec2 id = floor(g);
    vec2 l = fract(g);
    vec2 key = id + vec2(seed * 13.1, seed * 7.7);
    float present = step(hash12(key), density);
    vec2 h = hash22(key + vec2(3.3, 9.1));
    float life = fract(h.y + u_time * speed * (0.08 + 0.06 * h.x));
    float fade = smoothstep(0.0, 0.1, life) * (1.0 - smoothstep(0.8, 1.0, life));
    vec2 dp = vec2(0.5 + (h.x - 0.5) * 0.5, mix(DROP_TOP, 0.3, life));
    vec2 q = (l - dp) / vec2(0.16, 0.22);
    float dist = length(q) - 1.0;
    float body = (1.0 - smoothstep(-0.2, 0.0, dist)) * present * fade;
    float tr = (1.0 - smoothstep(0.0, 0.07, abs(l.x - dp.x))) * step(dp.y, l.y) * step(l.y, DROP_TOP);
    float trail = tr * present * fade * 0.5;
    vec2 off = -q * body + vec2((l.x - dp.x) * 4.0, 0.0) * trail;
    return vec3(
        off * cell * 0.35, body * pow(max(dot(normalize(q + 0.0001), vec2(-0.5, 0.7)), 0.0), 6.0)
    );
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = uv * asp;
    float cell = size * u_px / u_resolution.y;
    vec3 a = drops(p, cell, 0.0);
    vec3 b = drops(p + vec2(0.37, 0.21), cell * 0.6, 1.0);
    vec2 off = (a.xy + b.xy) * refraction;
    vec4 c = sceneAt(uv + off / asp);
    c.rgb += (a.z + b.z) * SPECULAR_GAIN;
    return c;
}

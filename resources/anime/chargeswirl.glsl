#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sdf.glsl"

uniform float arms;
uniform float twist;
uniform float speed;
uniform float particles;
uniform vec4 color;
uniform float radius;
uniform float amount;

const float LANES = 48.0;
const float PARTICLE_W = 2.5;
const float PARTICLE_ASPECT = 12.0;
const float CELL_DIV = 8.0;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution;
    float r = length(p);
    float R = max(radius * u_px, 8.0);
    float n = max(floor(arms), 1.0);
    float A = angleOf(p) - twist / n * log(max(r, 1.0) / R) + radians(speed) * u_time;
    float env = 1.0 - smoothstep(0.4 * R, R, r);

    float armV = pow(0.5 + 0.5 * cos(n * A), 3.0) * env * smoothstep(0.0, 0.08 * R, r);

    float lc = A / TAU * LANES;
    float lane = mod(floor(lc), LANES);
    float lx = (fract(lc) - 0.5) * TAU * r / LANES;
    float cellH = R / CELL_DIV;
    float h1 = hash12(vec2(lane, 5.0));
    float h2 = hash12(vec2(lane, 9.0));
    float q = r / cellH + u_time * (0.8 + 1.2 * h1) + h2 * 20.0;
    float row = floor(q);
    float ly = (fract(q) - 0.5) * cellH;
    float alive = step(1.0 - clamp(particles, 0.0, 1.0), hash12(vec2(lane + 13.0, mod(row, 64.0))));
    float part = alive *
        exp(-(lx * lx) / (PARTICLE_W * PARTICLE_W) -
            (ly * ly) / (PARTICLE_W * PARTICLE_W * PARTICLE_ASPECT)) *
        env;

    float core = 1.0 / (1.0 + r * 10.0 / R);
    float v = armV * 0.6 + part + core * 0.9;
    float m = clamp(v, 0.0, 1.5) * clamp(amount, 0.0, 1.0) * color.a;
    return vec4(scene.rgb + color.rgb * m, max(scene.a, clamp(m, 0.0, 1.0)));
}

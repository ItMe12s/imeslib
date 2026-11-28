#include "imes.imeslib/fbm.glsl"

uniform float decay;
uniform float speed;
uniform float turbulence;
uniform float brush;
uniform float radius;
uniform vec4 color;

float psi(vec2 q) {
    return fbm(q, 2.0);
}

vec4 effect(vec4 scene, vec2 uv) {
    float dt = min(u_delta, 0.05);
    vec2 q = uv * u_resolution / (u_px * 320.0) + u_time * 0.04;
    float p0 = psi(q);
    vec2 curl = vec2(psi(q + vec2(0.0, 0.1)) - p0, p0 - psi(q + vec2(0.1, 0.0))) * 10.0;
    vec2 vel = speed * (vec2(0.0, 0.3) + turbulence * curl);
    vec3 dye = texture2D(u_prev, uv - vel * u_px * u_texel * dt).rgb;
    dye = max(dye * pow(max(decay, 0.0001), dt * 60.0) - 1.0 / 255.0, 0.0);
    float d = length((uv - u_anchor) * u_resolution) / u_px;
    float shape = brush * color.a * (1.0 - smoothstep(0.0, radius, d));
    return vec4(max(dye, color.rgb * shape), 1.0);
}

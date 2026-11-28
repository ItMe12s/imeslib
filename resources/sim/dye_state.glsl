#include "imes.imeslib/fbm.glsl"
#include "imes.imeslib/sim_common.glsl"

uniform float decay;
uniform float speed;
uniform float turbulence;
uniform float brush;
uniform float radius;
uniform vec4 color;

const float FIELD_SCALE = 320.0;
const float FIELD_DRIFT = 0.04;
const float CURL_STEP = 0.1;
const float CURL_GAIN = 10.0;
const float MAX_DT = 0.05;

float psi(vec2 q) {
    return fbm(q, 2.0);
}

vec4 effect(vec4 scene, vec2 uv) {
    float dt = min(u_delta, MAX_DT);
    vec2 q = uv * u_resolution / (u_px * FIELD_SCALE) + u_time * FIELD_DRIFT;
    float p0 = psi(q);
    vec2 curl =
        vec2(psi(q + vec2(0.0, CURL_STEP)) - p0, p0 - psi(q + vec2(CURL_STEP, 0.0))) * CURL_GAIN;
    vec2 vel = speed * (vec2(0.0, 0.3) + turbulence * curl);
    vec3 dye = texture2D(u_prev, uv - vel * u_px * u_texel * dt).rgb;
    dye = max(dye * pow(max(decay, 0.0001), dt * REF_FPS) - QUANT, 0.0);
    float d = simAnchorDist(uv);
    float shape = brush * color.a * (1.0 - smoothstep(0.0, radius, d));
    return vec4(max(dye, color.rgb * shape), 1.0);
}

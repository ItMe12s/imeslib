#include "imes.imeslib/bits.glsl"

uniform float diffusion;
uniform float decay;
uniform float brush;
uniform float radius;

float tAt(vec2 uv) {
    return unpack16(texture2D(u_prev, uv).rg);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 o = u_texel;
    float t0 = tAt(uv);
    float avg = (t0 + tAt(uv + vec2(o.x, 0.0)) + tAt(uv - vec2(o.x, 0.0)) +
        tAt(uv + vec2(0.0, o.y)) + tAt(uv - vec2(0.0, o.y))) * 0.2;
    float t = mix(t0, avg, diffusion) * pow(max(decay, 0.0001), u_delta * 60.0) - 0.00002;
    float d = length((uv - u_anchor) * u_resolution) / u_px;
    t = max(t, brush * (1.0 - smoothstep(0.0, radius, d)));
    return vec4(pack16(max(t, 0.0)), 0.0, 1.0);
}

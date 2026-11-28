#include "imes.imeslib/mat_common.glsl"

uniform vec4 color1;
uniform vec4 color2;
uniform float angle;
uniform int mode;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = matNorm(local, u_quad);
    float t = clamp(matSweep(n, angle), 0.0, 1.0);
    vec3 tint = mix(color1.rgb, color2.rgb, t);
    if (mode == 0) return vec4(src.rgb * tint, src.a);
    vec3 c = src.rgb / max(src.a, 0.0001);
    vec3 lo = 2.0 * c * tint;
    vec3 hi = 1.0 - 2.0 * (1.0 - c) * (1.0 - tint);
    vec3 o = mix(lo, hi, step(0.5, c));
    return vec4(o * src.a, src.a);
}

#include "imes.imeslib/mat_reveal_common.glsl"

uniform float progress;
uniform float scale;
uniform float edge;
uniform vec4 edgecolor;

const float OCTAVE_OFFSET = 5.1;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = matNorm(local, u_quad);
    float w = max(edge, 0.001);
    float k = revealField(n, scale, OCTAVE_OFFSET, w, progress);
    float glow = (1.0 - smoothstep(0.0, w, k)) * edgecolor.a;
    vec3 c = src.rgb / max(src.a, 0.0001);
    c = mix(c, edgecolor.rgb, glow) + edgecolor.rgb * glow * 0.5;
    float a = revealAlpha(src.a, k);
    return vec4(c * a, a);
}

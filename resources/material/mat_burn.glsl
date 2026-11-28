#include "imes.imeslib/mat_reveal_common.glsl"

uniform float progress;
uniform float scale;
uniform float width;

const float OCTAVE_OFFSET = 11.7;
const float CHAR_DARKEN = 0.12;
const vec3 EMBER_DIM = vec3(1.0, 0.22, 0.02);
const vec3 EMBER_HOT = vec3(1.0, 0.9, 0.5);

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = matNorm(local, u_quad);
    float w = max(width, 0.001);
    float k = revealField(n, scale, OCTAVE_OFFSET, w, progress);
    float t = k / w;
    vec3 c = src.rgb / max(src.a, 0.0001);
    c = mix(c, c * CHAR_DARKEN, 1.0 - smoothstep(0.35, 1.0, t));
    float heat = 1.0 - smoothstep(0.0, 0.45, t);
    vec3 ember = mix(EMBER_DIM, EMBER_HOT, heat * heat);
    c = mix(c, ember, heat);
    float a = revealAlpha(src.a, k);
    return vec4(c * a, a);
}

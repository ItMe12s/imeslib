#include "imes.imeslib/bloom_common.glsl"

uniform sampler2D u_s0;
uniform sampler2D u_s1;
uniform sampler2D u_s2;
uniform int axes;
uniform float strength;
uniform vec4 tint;

vec4 effect(vec4 scene, vec2 uv) {
    vec3 sum = texture2D(u_scene, uv).rgb;
    if (axes > 1) sum += texture2D(u_s0, uv).rgb;
    if (axes > 2) sum += texture2D(u_s1, uv).rgb;
    if (axes > 3) sum += texture2D(u_s2, uv).rgb;
    vec3 glow = sum * strength * tint.rgb;
    vec4 base = straightAlpha(texture2D(u_input, uv));
    return addGlow(base, glow);
}

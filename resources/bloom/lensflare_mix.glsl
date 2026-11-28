#include "imes.imeslib/bloom_common.glsl"
#include "imes.imeslib/color.glsl"

uniform float strength;
uniform float lens;
uniform vec4 tint;

const vec3 LENS_PHASE = vec3(0.0, 0.33, 0.67);

vec4 effect(vec4 scene, vec2 uv) {
    vec3 sum = tent3(uv, u_sceneTexel);
    float t = length(uv - vec2(0.5)) * CORNER_SCALE;
    vec3 gradient = palette(t, vec3(0.6), vec3(0.4), vec3(1.0), LENS_PHASE);
    vec3 glow = sum * mix(vec3(1.0), gradient, lens) * strength * tint.rgb;
    vec4 base = straightAlpha(texture2D(u_input, uv));
    return addGlow(base, glow);
}

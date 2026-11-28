#include "imes.imeslib/bloom_common.glsl"

uniform float strength;
uniform vec4 tint;
uniform int mode;

vec4 effect(vec4 scene, vec2 uv) {
    vec3 glow = tent3(uv, u_sceneTexel) * strength * tint.rgb;
    vec4 base = straightAlpha(texture2D(u_input, uv));
    vec3 src = base.rgb * base.a;
    vec3 rgb = src + glow;
    if (mode == 1) rgb = 1.0 - (1.0 - src) * (1.0 - min(glow, 1.0));
    float a = glowAlpha(base.a, glow);
    return vec4(rgb / max(a, 0.0001), a);
}

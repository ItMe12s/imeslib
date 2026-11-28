#include "imes.imeslib/sim_common.glsl"

uniform vec4 color;
uniform int mode;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 base = straightAlpha(texture2D(u_input, uv));
    float a = texture2D(u_scene, uv).r * color.a * amount;
    if (mode == 1) return vec4(base.rgb + color.rgb * a, max(base.a, a));
    return overStraight(vec4(color.rgb, a), base);
}

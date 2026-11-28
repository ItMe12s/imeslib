#include "imes.imeslib/sim_common.glsl"

uniform vec4 alivecolor;
uniform vec4 deadcolor;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 c = simCenter(uv);
    float v = texture2D(u_scene, c).g;
    vec4 cp = unpremul(mix(premul(deadcolor), premul(alivecolor), v));
    vec4 base = straightAlpha(texture2D(u_input, uv));
    return overStraight(vec4(cp.rgb, cp.a * amount), base);
}

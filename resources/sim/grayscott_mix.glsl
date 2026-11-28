#include "imes.imeslib/sim_common.glsl"

uniform vec4 color;
uniform vec4 basecolor;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float b = simField(u_scene, uv, u_sceneTexel, true);
    vec4 ramp = mix(basecolor, color, smoothstep(0.05, 0.35, b));
    vec4 base = straightAlpha(texture2D(u_input, uv));
    return overStraight(vec4(ramp.rgb, ramp.a * amount), base);
}

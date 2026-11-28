#include "imes.imeslib/sim_common.glsl"

uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float t = clamp(simField(u_scene, uv, u_sceneTexel, false), 0.0, 1.0) * 5.0;
    vec3 c = mix(vec3(0.0), vec3(0.35, 0.02, 0.35), clamp(t, 0.0, 1.0));
    c = mix(c, vec3(0.9, 0.1, 0.05), clamp(t - 1.0, 0.0, 1.0));
    c = mix(c, vec3(1.0, 0.65, 0.1), clamp(t - 2.0, 0.0, 1.0));
    c = mix(c, vec3(1.0, 1.0, 0.55), clamp(t - 3.0, 0.0, 1.0));
    c = mix(c, vec3(1.0), clamp(t - 4.0, 0.0, 1.0));
    vec4 base = straightAlpha(texture2D(u_input, uv));
    return overStraight(vec4(c, smoothstep(0.0, 0.75, t) * amount), base);
}

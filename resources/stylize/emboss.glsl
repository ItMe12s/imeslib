#include "imes.imeslib/stylize_common.glsl"

uniform float angle;
uniform float strength;
uniform float depth;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float a = radians(angle);
    vec2 o = vec2(cos(a), sin(a)) * depth * u_px * u_sceneTexel;
    float e = clamp(0.5 + (lumaAt(uv + o) - lumaAt(uv - o)) * strength, 0.0, 1.0);
    return vec4(mix(scene.rgb, vec3(e), amount), scene.a);
}

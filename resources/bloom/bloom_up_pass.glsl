#include "imes.imeslib/bloom_common.glsl"

uniform sampler2D u_down;
uniform float radius;
uniform float scatter;

vec4 effect(vec4 scene, vec2 uv) {
    vec3 low = tent3(uv, radius * u_sceneTexel);
    return vec4(mix(texture2D(u_down, uv).rgb, low, mix(0.05, 0.95, scatter)), 1.0);
}

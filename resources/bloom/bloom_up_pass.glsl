#include "imes.imeslib/bloom_common.glsl"

uniform sampler2D u_down;
uniform float radius;

vec4 effect(vec4 scene, vec2 uv) {
    return vec4(tent3(uv, radius * u_sceneTexel) + texture2D(u_down, uv).rgb, 1.0);
}

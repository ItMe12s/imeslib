#include "imes.imeslib/grayscott_common.glsl"

vec4 effect(vec4 scene, vec2 uv) {
    return gsStep(u_scene, uv, u_texel);
}

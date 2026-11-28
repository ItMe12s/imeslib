#include "imes.imeslib/color.glsl"

uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float y = luma(scene.rgb);
    return vec4(mix(scene.rgb, vec3(y), amount), scene.a);
}

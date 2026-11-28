#include "imes.imeslib/color.glsl"

uniform float threshold;

const float SOFT_RANGE = 0.2;

vec4 effect(vec4 scene, vec2 uv) {
    float y = luma(scene.rgb);
    return vec4(scene.rgb * smoothstep(threshold, threshold + SOFT_RANGE, y), 1.0);
}

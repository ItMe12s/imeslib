#include "imes.imeslib/color.glsl"

uniform float threshold;
uniform float softness;
uniform vec4 low;
uniform vec4 high;

vec4 effect(vec4 scene, vec2 uv) {
    float y = luma(scene.rgb);
    float t = smoothstep(threshold - softness, threshold + softness + 0.0001, y);
    return vec4(mix(low.rgb, high.rgb, t), scene.a);
}

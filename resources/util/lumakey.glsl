#include "imes.imeslib/color.glsl"

uniform float low;
uniform float high;
uniform float softness;
uniform bool invert;

vec4 effect(vec4 scene, vec2 uv) {
    float l = luma(scene.rgb);
    float s = max(softness, 0.0001);
    float keep = smoothstep(low - s, low, l) * (1.0 - smoothstep(high, high + s, l));
    if (invert) keep = 1.0 - keep;
    return vec4(scene.rgb, scene.a * keep);
}

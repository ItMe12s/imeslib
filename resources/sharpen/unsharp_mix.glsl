#include "imes.imeslib/math.glsl"

uniform float amount;
uniform float threshold;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 src = straightAlpha(texture2D(u_input, uv));
    vec3 diff = src.rgb - scene.rgb;
    float edge = abs(dot(diff, LUMA));
    float gate = smoothstep(threshold, threshold * 2.0 + 0.0001, edge);
    return vec4(src.rgb + diff * amount * gate, src.a);
}

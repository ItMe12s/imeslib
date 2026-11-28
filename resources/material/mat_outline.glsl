#include "imes.imeslib/mat_common.glsl"
#include "imes.imeslib/math.glsl"

uniform float width;
uniform vec4 color;
uniform float threshold;

const float TAP_STEP = TAU / 8.0;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 reach = u_uvRect.zw / u_quad.zw * width;
    float edge = 0.0;
    for (int i = 0; i < 8; i++) {
        float angle = float(i) * TAP_STEP;
        vec2 tap = uv + vec2(cos(angle), sin(angle)) * reach;
        if (tap != uvClamp(tap, u_uvRect)) continue;
        edge = max(edge, texture2D(CC_Texture0, tap).a);
    }
    float o = (1.0 - src.a) * smoothstep(threshold, min(threshold + 0.2, 1.0), edge);
    return src + vec4(color.rgb * color.a, color.a) * o;
}

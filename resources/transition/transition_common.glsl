#include "imes.imeslib/color.glsl"

vec4 transitionTarget(sampler2D tex, vec4 rect, vec2 uv, vec4 backdrop) {
    return overStraight(texture2D(tex, rect.xy + uv * rect.zw), backdrop);
}

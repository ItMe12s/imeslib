#include "imes.imeslib/blur_common.glsl"
#include "imes.imeslib/color.glsl"

uniform sampler2D u_blur;
uniform vec4 color;
uniform vec2 offset;
uniform float strength;
uniform float spread;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 src = straightAlpha(texture2D(u_input, uv));
    if (!u_transparent) return src;
    float amount = texture2D(u_blur, uv - offset * u_px / u_resolution).a;
    float shadow = glowCurve(amount, spread, strength * color.a);
    return overStraight(src, vec4(color.rgb, shadow));
}

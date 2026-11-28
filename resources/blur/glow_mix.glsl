#include "imes.imeslib/blur_common.glsl"
#include "imes.imeslib/color.glsl"

uniform sampler2D u_blur;
uniform vec4 color;
uniform float strength;
uniform float spread;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 src = straightAlpha(texture2D(u_input, uv));
    vec4 blur = texture2D(u_blur, uv);
    float amount = u_transparent ? blur.a : luma(blur.rgb);
    float glow = glowCurve(amount, spread, strength * color.a);
    if (!u_transparent) return vec4(src.rgb + color.rgb * glow, src.a);
    return overStraight(src, vec4(color.rgb, glow));
}

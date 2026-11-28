#include "imes.imeslib/ui_common.glsl"
#include "imes.imeslib/color.glsl"
#include "imes.imeslib/dither.glsl"

uniform sampler2D u_blur;
uniform float radius;
uniform float inset;
uniform vec4 tint;
uniform float noise;
uniform float saturation;
uniform vec4 bordercolor;
uniform float borderwidth;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 src = straightAlpha(texture2D(u_input, uv));
    vec4 blur = straightAlpha(texture2D(u_blur, uv));
    float d = uiBoxDist(uv, inset, radius);
    float m = fill(d, 1.0);
    vec3 rgb = mix(vec3(luma(blur.rgb)), blur.rgb, saturation);
    rgb = mix(rgb, tint.rgb, tint.a);
    rgb += (ign(uv * u_resolution) - 0.5) * noise;
    float edge = m * (1.0 - fill(d + borderwidth * u_px, 1.0));
    rgb = mix(rgb, bordercolor.rgb, edge * bordercolor.a);
    return vec4(mix(src.rgb, clamp(rgb, 0.0, 1.0), m), mix(src.a, 1.0, m));
}

#include "imes.imeslib/fbm.glsl"
#include "imes.imeslib/math.glsl"

uniform float wobble;
uniform float levels;
uniform float edges;
uniform float paper;
uniform float saturation;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 pix = uv * u_resolution;
    vec2 q = vec2(fbm(pix / 70.0, 3.0), fbm(pix / 70.0 + vec2(5.2, 1.3), 3.0)) - 0.5;
    vec2 wuv = uv + q * 2.0 * wobble * u_px / u_resolution;
    vec4 orig = straightAlpha(texture2D(u_input, wuv));
    vec3 wash = straightAlpha(texture2D(u_scene, wuv)).rgb;

    float steps = max(levels, 2.0);
    vec3 col = mix(wash, orig.rgb, 0.3);
    vec3 lv = col * steps;
    col = (floor(lv) + smoothstep(0.3, 0.7, fract(lv))) / steps;
    col -= max(wash - orig.rgb, 0.0) * edges * 2.0;

    float grain = fbm(pix / 3.0, 3.0) * 0.6 + fbm(pix / 40.0, 2.0) * 0.4;
    col *= 1.0 + (grain - 0.5) * paper;
    float l = dot(col, LUMA);
    col = mix(vec3(l), col, saturation);
    return vec4(mix(orig.rgb, clamp(col, 0.0, 1.0), amount), orig.a);
}

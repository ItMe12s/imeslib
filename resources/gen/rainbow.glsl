#include "imes.imeslib/color.glsl"
#include "imes.imeslib/sdf.glsl"

uniform float radius;
uniform float thickness;
uniform float softness;
uniform float angle;
uniform float sweep;
uniform float saturation;
uniform vec4 color;
uniform float amount;

const float HUE_SPAN = 0.8;
const float SWEEP_FEATHER = 12.0;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float r = length(p);
    float t = (r - (radius - 0.5 * thickness)) / max(thickness, 1.0);
    vec3 rgb = hsv2rgb(vec3((1.0 - clamp(t, 0.0, 1.0)) * HUE_SPAN, saturation, 1.0)) * color.rgb;
    float edge = max(softness, 1.0 / u_px);
    float m = 1.0 - smoothstep(0.5 * thickness - edge, 0.5 * thickness + edge, abs(r - radius));
    float da = abs(mod(degrees(angleOf(p)) - angle + 180.0, 360.0) - 180.0);
    m *= 1.0 - smoothstep(0.5 * sweep - SWEEP_FEATHER, 0.5 * sweep, da);
    return vec4(mix(scene.rgb, rgb, m * color.a * amount), scene.a);
}

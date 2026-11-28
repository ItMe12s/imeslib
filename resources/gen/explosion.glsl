#include "imes.imeslib/fbm.glsl"

uniform float progress;
uniform float radius;
uniform float fps;
uniform vec4 color;
uniform vec4 outlinecolor;
uniform float amount;

const vec3 HOT = vec3(1.0, 0.92, 0.35);
const vec3 EMBER_TINT = vec3(0.9, 0.3, 0.2);
const vec3 WHITE_HOT = vec3(1.0, 0.97, 0.8);
const float RIM_LEVEL = 0.07;
const float BODY_LEVEL = 0.28;
const float MID_LEVEL = 0.5;
const float CORE_LEVEL = 0.72;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float pr = clamp(progress, 0.0, 1.0);
    float rest = 1.0 - pr;
    float rad = max(radius * (0.25 + 0.75 * (1.0 - rest * rest * rest)), 1.0);
    vec2 q = p / rad;
    float seed = floor(u_time * max(fps, 0.0001)) * 3.7;
    float n = fbm(q * 1.6 + vec2(seed, seed * 0.37), 3.0);
    float heat = 1.0 - (length(q) + (n - 0.5) * 0.55);
    float h = heat - pr * 0.3;
    float w = max(1.0 / (u_px * rad), 0.002);
    vec3 yellow = mix(color.rgb, HOT, 0.8);
    vec3 rgb = outlinecolor.rgb;
    rgb = mix(rgb, color.rgb * EMBER_TINT, smoothstep(RIM_LEVEL - w, RIM_LEVEL + w, heat));
    rgb = mix(rgb, color.rgb, smoothstep(BODY_LEVEL - w, BODY_LEVEL + w, h));
    rgb = mix(rgb, yellow, smoothstep(MID_LEVEL - w, MID_LEVEL + w, h));
    rgb = mix(rgb, WHITE_HOT, smoothstep(CORE_LEVEL - w, CORE_LEVEL + w, h));
    float a = smoothstep(0.0, w, heat) * (1.0 - smoothstep(0.65, 1.0, pr)) * color.a * amount;
    return vec4(mix(scene.rgb, rgb, a), scene.a);
}

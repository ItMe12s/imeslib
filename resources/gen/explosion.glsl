#include "imes.imeslib/fbm.glsl"

uniform float progress;
uniform float radius;
uniform float fps;
uniform vec4 color;
uniform vec4 outlinecolor;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float pr = clamp(progress, 0.0, 1.0);
    float rad = max(radius * (0.25 + 0.75 * (1.0 - pow(1.0 - pr, 3.0))), 1.0);
    vec2 q = p / rad;
    float seed = floor(u_time * max(fps, 0.0001)) * 3.7;
    float n = fbm(q * 1.6 + vec2(seed, seed * 0.37), 3.0);
    float heat = 1.0 - (length(q) + (n - 0.5) * 0.55);
    float h = heat - pr * 0.3;
    float w = max(1.0 / (u_px * rad), 0.002);
    vec3 yellow = mix(color.rgb, vec3(1.0, 0.92, 0.35), 0.8);
    vec3 rgb = outlinecolor.rgb;
    rgb = mix(rgb, color.rgb * vec3(0.9, 0.3, 0.2), smoothstep(0.07 - w, 0.07 + w, heat));
    rgb = mix(rgb, color.rgb, smoothstep(0.28 - w, 0.28 + w, h));
    rgb = mix(rgb, yellow, smoothstep(0.5 - w, 0.5 + w, h));
    rgb = mix(rgb, vec3(1.0, 0.97, 0.8), smoothstep(0.72 - w, 0.72 + w, h));
    float a = smoothstep(0.0, w, heat) * (1.0 - smoothstep(0.65, 1.0, pr)) * color.a * amount;
    return vec4(mix(scene.rgb, rgb, a), scene.a);
}

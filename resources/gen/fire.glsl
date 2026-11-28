#include "imes.imeslib/fbm.glsl"

uniform float height;
uniform float width;
uniform float turbulence;
uniform float speed;
uniform vec4 color;
uniform float amount;

const vec3 EMBER_TINT = vec3(0.35, 0.08, 0.05);
const vec3 FLAME_TIP = vec3(1.0, 0.85, 0.3);
const vec3 WHITE_HOT = vec3(1.0, 0.96, 0.8);

vec3 fireRamp(float t, vec3 c) {
    vec3 c0 = c * EMBER_TINT;
    vec3 c2 = mix(c, FLAME_TIP, 0.7);
    vec3 r = mix(vec3(0.0), c0, smoothstep(0.0, 0.25, t));
    r = mix(r, c, smoothstep(0.25, 0.5, t));
    r = mix(r, c2, smoothstep(0.5, 0.75, t));
    return mix(r, WHITE_HOT, smoothstep(0.75, 1.0, t));
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float h = p.y / max(height, 1.0);
    float x = p.x / max(width * 0.5, 1.0);
    vec2 np = domainWarp(vec2(x * 1.5, h * 2.5 - u_time * speed * 1.4), 0.35 * turbulence, 2.0);
    float n = fbm(np, 4.0);
    float base = clamp(1.0 - h, 0.0, 1.0) * clamp(1.0 - abs(x) * (0.9 + 1.2 * h), 0.0, 1.0);
    float heat = clamp(base * 1.6 + (n - 0.5) * turbulence * 1.4 - 0.15, 0.0, 1.0);
    heat *= smoothstep(-0.05, 0.05, h);
    vec3 f = fireRamp(heat, color.rgb) * smoothstep(0.02, 0.2, heat);
    return vec4(scene.rgb + f * color.a * amount, scene.a);
}

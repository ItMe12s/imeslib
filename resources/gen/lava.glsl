#include "imes.imeslib/fbm.glsl"
#include "imes.imeslib/noise.glsl"

uniform float scale;
uniform float speed;
uniform vec4 color;
uniform float amount;

const vec3 CRUST = vec3(0.07, 0.03, 0.03);
const vec3 WHITE_HOT = vec3(1.0, 0.9, 0.4);
const float CRACK_WIDTH = 0.3;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution / u_resolution.y * scale;
    float t = u_time * speed;
    vec2 w = domainWarp(p + vec2(t * 0.3, t * 0.2), 0.5, 2.0);
    vec2 cl = cellular(w * 1.2);
    float crack = 1.0 - smoothstep(0.0, CRACK_WIDTH, cl.y - cl.x);
    float heat = clamp(crack * 0.9 + (fbm(w * 2.0 - vec2(0.0, t), 3.0) - 0.5) * 0.5 + 0.1, 0.0, 1.0);
    vec3 rgb = mix(CRUST, color.rgb, smoothstep(0.2, 0.6, heat));
    rgb = mix(rgb, WHITE_HOT, smoothstep(0.6, 1.0, heat));
    return vec4(mix(scene.rgb, rgb, color.a * amount), scene.a);
}

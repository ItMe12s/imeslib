#include "imes.imeslib/fbm.glsl"
#include "imes.imeslib/sdf.glsl"

uniform float radius;
uniform float swirl;
uniform float speed;
uniform vec4 color;
uniform vec4 edgecolor;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px / max(radius, 1.0);
    float r = length(p);
    vec2 q = rot2(swirl * 3.0 * (1.0 - clamp(r, 0.0, 1.0)) + u_time * speed) * p;
    float n = fbm(q * 2.2, 4.0);
    float arm = 0.5 + 0.5 * cos(3.0 * angleOf(q) - 4.0 * r);
    float body = mix(n, arm, 0.5);
    float inside = 1.0 - smoothstep(1.0 - 1.0 / (u_px * radius), 1.0 + 1.0 / (u_px * radius), r);
    vec3 disc = mix(color.rgb * 0.15, color.rgb * 1.3, body) * (0.25 + 0.75 * smoothstep(0.0, 0.9, r));
    float rim = exp(-abs(r - 1.0) * radius / 12.0) * (0.7 + 0.5 * n);
    vec3 rgb = mix(scene.rgb, disc, inside * 0.95 * color.a * amount);
    return vec4(rgb + edgecolor.rgb * edgecolor.a * rim * amount, scene.a);
}

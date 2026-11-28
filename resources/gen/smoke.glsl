#include "imes.imeslib/fbm.glsl"

uniform float height;
uniform float width;
uniform float speed;
uniform vec4 color;
uniform float amount;

const float WIDEN = 1.5;
const float NOISE_SCALE = 1.5;
const vec2 SHADE_OFFSET = vec2(-0.12, 0.16);
const float SHADE_GAIN = 4.0;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float h = p.y / max(height, 1.0);
    float x = p.x / max(width * 0.5 * (1.0 + WIDEN * h), 1.0);
    vec2 np = vec2(x * 1.2, h * 2.0 - u_time * speed * 0.5) * NOISE_SCALE;
    float n = fbm(np, 4.0);
    float nl = fbm(np + SHADE_OFFSET, 4.0);
    float env = clamp(1.0 - abs(x), 0.0, 1.0) * clamp(1.0 - h, 0.0, 1.0) * smoothstep(-0.05, 0.1, h);
    float a = smoothstep(0.15, 0.7, n * env * 2.0);
    float lit = clamp(0.5 + (n - nl) * SHADE_GAIN, 0.0, 1.0);
    vec3 rgb = color.rgb * (0.55 + 0.55 * lit);
    return vec4(mix(scene.rgb, rgb, a * color.a * amount), scene.a);
}

#include "imes.imeslib/fbm.glsl"

uniform float amount;
uniform float scale;
uniform float speed;
uniform float angle;
uniform vec4 color1;
uniform vec4 color2;

const vec2 DRIFT = vec2(0.35, -0.2);
const float EDGE_GAIN = 1.4;
const float EDGE_BIAS = 0.45;
const float NOISE_GAIN = 1.4;
const float COLOR_START = 0.2;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 aspect = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 dir = vec2(cos(radians(angle)), sin(radians(angle)));
    float t = u_time * speed;
    float n = fbm(uv * aspect * scale + dir * t + t * DRIFT, 3.0);
    float edge = dot(uv - 0.5, dir) + 0.5;
    float v = clamp(edge * EDGE_GAIN - EDGE_BIAS + (n - 0.5) * NOISE_GAIN, 0.0, 1.0);
    v = smoothstep(0.0, 1.0, v);
    vec3 leak = mix(color1.rgb, color2.rgb, smoothstep(COLOR_START, 1.0, v));
    float k = clamp(v * amount * mix(color1.a, color2.a, v), 0.0, 1.0);
    return vec4(1.0 - (1.0 - scene.rgb) * (1.0 - leak * k), scene.a);
}

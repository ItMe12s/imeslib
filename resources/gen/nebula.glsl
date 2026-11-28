#include "imes.imeslib/fbm.glsl"

uniform float scale;
uniform float speed;
uniform vec4 color;
uniform vec4 accentcolor;
uniform float amount;

const vec2 DRIFT = vec2(0.3, -0.2);
const float GAMMA = 2.2;
const float GAIN = 3.0;

vec4 effect(vec4 scene, vec2 uv) {
    float t = u_time * speed;
    vec2 p = uv * u_resolution / u_resolution.y * scale + t * DRIFT;
    vec2 w = domainWarp(p, 0.7, 3.0);
    float n = fbm(w, 4.0);
    float m = fbm(w * 1.7 + 3.0, 3.0);
    vec3 rgb = mix(color.rgb, accentcolor.rgb, smoothstep(0.3, 0.7, m)) * pow(n, GAMMA) * GAIN;
    return vec4(scene.rgb + rgb * color.a * amount, scene.a);
}

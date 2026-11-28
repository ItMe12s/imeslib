#include "imes.imeslib/noise.glsl"

uniform float scale;
uniform float speed;
uniform float sharpness;
uniform vec4 color;
uniform float amount;

const float EDGE_WIDTH = 0.5;
const float GAIN = 0.6;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution / u_resolution.y * scale;
    float t = u_time * speed;
    vec2 a = cellular(
        p + vec2(sin(t * 0.9 + p.y * 0.7), cos(t * 0.8 + p.x * 0.6)) * 0.4 + vec2(t * 0.2, 0.0)
    );
    vec2 b = cellular(
        p * 1.4 + vec2(5.2, 1.7) + vec2(cos(t * 0.7 + p.y), sin(t * 0.6 + p.x * 0.8)) * 0.4 -
        vec2(0.0, t * 0.15)
    );
    vec2 web = pow(1.0 - smoothstep(0.0, EDGE_WIDTH, vec2(a.y - a.x, b.y - b.x)), vec2(sharpness));
    return vec4(scene.rgb + color.rgb * color.a * (web.x + web.y) * GAIN * amount, scene.a);
}

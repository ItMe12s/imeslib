#include "imes.imeslib/ui_common.glsl"

uniform float radius;
uniform float inset;
uniform vec4 color;
uniform float size;
uniform float speed;

vec4 effect(vec4 scene, vec2 uv) {
    float d = uiBoxDist(uv, inset, radius);
    float breath = 0.5 + 0.5 * sin(u_time * speed * 6.28318530718);
    float glow = exp(-max(d, 0.0) / max(size * u_px, 1.0)) * (0.35 + 0.65 * breath);
    return uiOver(scene, vec4(color.rgb, color.a * glow));
}

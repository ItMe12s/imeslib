#include "imes.imeslib/color.glsl"

uniform float scale;
uniform float speed;
uniform float hue;
uniform vec4 color;
uniform float amount;

const vec3 PALETTE_PHASE = vec3(0.0, 0.33, 0.67);
const vec2 CENTER = vec2(0.9, 0.5);

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution / u_resolution.y * scale;
    float t = u_time * speed;
    float v = sin(p.x + t) + sin((p.y + t * 0.7) * 1.3) + sin((p.x + p.y + t) * 0.7);
    v += sin(length(p - scale * CENTER) * 1.5 - t);
    vec3 rgb = palette(v * 0.125 + 0.5 + hue / 360.0, vec3(0.5), vec3(0.5), vec3(1.0), PALETTE_PHASE);
    return vec4(mix(scene.rgb, rgb * color.rgb, color.a * amount), scene.a);
}

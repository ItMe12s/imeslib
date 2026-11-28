#include "imes.imeslib/pattern.glsl"

uniform float radius;
uniform float hexsize;
uniform vec2 hit;
uniform float hitprogress;
uniform vec4 color;
uniform float amount;

const float MIN_HEX_SIZE = 4.0;
const float HEX_BORDER = 0.07;
const float RIM_WIDTH = 3.0;
const float RIPPLE_SPREAD = 1.3;
const float RIPPLE_WIDTH = 0.1;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float aa = 1.0 / u_px;
    float r = length(p);
    float hs = max(hexsize, MIN_HEX_SIZE);
    float edge = pow(clamp(r / max(radius, 1.0), 0.0, 1.0), 4.0);
    vec4 hc = hexCell(p / hs);
    float hexl = fill(hc.z - HEX_BORDER, aa / hs);
    vec2 hp = (hit - u_anchor) * u_resolution / u_px;
    float pr = clamp(hitprogress, 0.0, 1.0);
    float ring =
        exp(-pow((length(p - hp) - pr * radius * RIPPLE_SPREAD) / (radius * RIPPLE_WIDTH), 2.0)) *
        (1.0 - pr);
    float shimmer = 0.85 + 0.15 * sin(u_time * 2.0 + hc.x * 1.7 + hc.y * 2.9);
    float inside = fill(r - radius, aa);
    float v =
        inside * (0.1 + 0.6 * edge + hexl * (0.25 + 0.5 * edge + 2.5 * ring) * shimmer + 0.6 * ring);
    v += stroke(r - radius, RIM_WIDTH, aa) * 0.9 + glowExp(r - radius, 1.0 / 14.0, aa) * 0.35;
    return vec4(scene.rgb + color.rgb * color.a * v * amount, scene.a);
}

#include "imes.imeslib/color.glsl"

uniform float size;
uniform vec4 color1;
uniform vec4 color2;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 cell = floor(uv * u_resolution / max(size * u_px, 1.0));
    vec4 bg = mod(cell.x + cell.y, 2.0) < 0.5 ? color1 : color2;
    return overStraight(scene, bg);
}

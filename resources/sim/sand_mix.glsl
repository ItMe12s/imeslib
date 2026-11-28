#include "imes.imeslib/simlib.glsl"

uniform vec4 color;
uniform vec4 wallcolor;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 c = (floor(uv / u_sceneTexel) + 0.5) * u_sceneTexel;
    vec4 s = texture2D(u_scene, c);
    vec4 base = straightAlpha(texture2D(u_input, uv));
    if (s.r > 0.75) return simOver(base, wallcolor.rgb, wallcolor.a);
    if (s.r > 0.25) return simOver(base, color.rgb * (0.75 + 0.5 * s.g), color.a);
    return base;
}

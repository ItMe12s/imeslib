#include "imes.imeslib/sim_common.glsl"

uniform vec4 color;
uniform vec4 wallcolor;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 c = simCenter(uv);
    vec4 s = texture2D(u_scene, c);
    vec4 base = straightAlpha(texture2D(u_input, uv));
    if (s.r > WALL_MIN) return overStraight(wallcolor, base);
    if (s.r > SAND_MIN) return overStraight(vec4(color.rgb * (0.75 + 0.5 * s.g), color.a), base);
    return base;
}

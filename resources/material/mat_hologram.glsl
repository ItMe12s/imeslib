#include "imes.imeslib/color.glsl"
#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/mat_common.glsl"

uniform vec4 color;
uniform float lines;
uniform float glitch;

const float GLITCH_FPS = 12.0;
const float FLICKER_FPS = 24.0;
const float GLITCH_CHANCE = 0.12;
const float GLITCH_SHIFT = 0.12;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = matNorm(local, u_quad);
    float row = floor(n.y * lines);
    float slot = floor(u_time * GLITCH_FPS);
    float hit = step(1.0 - GLITCH_CHANCE * glitch, hash12(vec2(row, slot)));
    float shift = (hash12(vec2(row + 3.1, slot)) - 0.5) * GLITCH_SHIFT * hit;
    vec2 tap = uv + vec2(shift * u_uvRect.z, 0.0);
    vec4 s = vec4(0.0);
    if (tap == uvClamp(tap, u_uvRect)) s = v_color * texture2D(CC_Texture0, tap);
    vec3 c = s.rgb / max(s.a, 0.0001);
    float scan = 0.65 + 0.35 * (0.5 + 0.5 * sin(n.y * lines * TAU + u_time * 2.0));
    float flicker = mix(0.8, 1.0, hash11(floor(u_time * FLICKER_FPS)));
    float a = s.a * scan * flicker;
    vec3 holo = color.rgb * (0.4 + luma(c));
    return vec4(holo * a, a);
}

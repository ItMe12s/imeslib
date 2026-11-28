#include "imes.imeslib/color.glsl"
#include "imes.imeslib/hash.glsl"

uniform vec4 color;
uniform float lines;
uniform float glitch;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 lo = min(u_uvRect.xy, u_uvRect.xy + u_uvRect.zw);
    vec2 hi = max(u_uvRect.xy, u_uvRect.xy + u_uvRect.zw);
    vec2 n = (local - u_quad.xy) / u_quad.zw;
    float row = floor(n.y * lines);
    float slot = floor(u_time * 12.0);
    float hit = step(1.0 - 0.12 * glitch, hash12(vec2(row, slot)));
    float shift = (hash12(vec2(row + 3.1, slot)) - 0.5) * 0.12 * hit;
    vec2 tap = uv + vec2(shift * u_uvRect.z, 0.0);
    vec4 s = vec4(0.0);
    if (tap == clamp(tap, lo, hi)) s = v_color * texture2D(CC_Texture0, tap);
    vec3 c = s.rgb / max(s.a, 0.0001);
    float scan = 0.65 + 0.35 * (0.5 + 0.5 * sin(n.y * lines * 6.2831853 + u_time * 2.0));
    float flicker = mix(0.8, 1.0, hash11(floor(u_time * 24.0)));
    float a = s.a * scan * flicker;
    vec3 holo = color.rgb * (0.4 + luma(c));
    return vec4(holo * a, a);
}

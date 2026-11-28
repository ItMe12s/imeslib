#include "imes.imeslib/grayscott_common.glsl"
#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sim_common.glsl"

uniform float brush;
uniform float radius;
uniform float reset;

vec2 seedAt(vec2 px) {
    vec2 cell = floor(px / 72.0);
    vec2 center = (cell + 0.2 + 0.6 * hash22(cell)) * 72.0;
    float r = 8.0 + 8.0 * hash12(cell + vec2(7.0, 1.0));
    bool on = hash12(cell + vec2(3.3, 9.1)) < 0.5 && length(px - center) < r;
    return on ? vec2(0.5, 1.0) : vec2(1.0, 0.0);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 pv = texture2D(u_prev, uv);
    vec2 px = uv * u_resolution / u_px;
    vec2 ab;
    if (dot(pv, vec4(1.0)) == 0.0 || reset > 0.5) ab = seedAt(px);
    else {
        vec4 s = gsStep(u_prev, uv, u_texel);
        ab = vec2(gsDecode(s.rg), gsDecode(s.ba));
    }
    float d = simAnchorDist(uv);
    float w = brush * (1.0 - smoothstep(radius * 0.5, radius, d));
    ab = vec2(min(ab.x, 1.0 - 0.5 * w), max(ab.y, w));
    return vec4(pack16(ab.x), pack16(ab.y));
}

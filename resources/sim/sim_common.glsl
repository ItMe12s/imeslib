#include "imes.imeslib/bits.glsl"
#include "imes.imeslib/color.glsl"

const float DOOMFIRE_HEAT_MAX = 36.0;
const float WALL_MIN = 0.75;
const float SAND_CELL = 0.5;
const float SAND_MIN = 0.25;

vec2 simCenter(vec2 uv) {
    return (floor(uv / u_sceneTexel) + 0.5) * u_sceneTexel;
}

float simAnchorDist(vec2 uv) {
    return length((uv - u_anchor) * u_resolution) / u_px;
}

float simField(sampler2D s, vec2 uv, vec2 texel, bool second) {
    vec2 p = uv / texel - 0.5;
    vec2 i = floor(p);
    vec2 f = p - i;
    vec2 o = (i + 0.5) * texel;
    vec4 a = texture2D(s, o);
    vec4 b = texture2D(s, o + vec2(texel.x, 0.0));
    vec4 c = texture2D(s, o + vec2(0.0, texel.y));
    vec4 d = texture2D(s, o + texel);
    float va = unpack16(second ? a.ba : a.rg);
    float vb = unpack16(second ? b.ba : b.rg);
    float vc = unpack16(second ? c.ba : c.rg);
    float vd = unpack16(second ? d.ba : d.rg);
    return mix(mix(va, vb, f.x), mix(vc, vd, f.x), f.y);
}

float simEncode(float h) {
    return (clamp(h, -1.0, 1.0) * 32767.0 + 32768.0) / 65535.0;
}

float simSigned(float v) {
    return (v * 65535.0 - 32768.0) / 32767.0;
}

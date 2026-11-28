#include "imes.imeslib/sdf.glsl"

uniform float size;
uniform float gap;
uniform vec4 gapcolor;
uniform float roundness;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution;
    vec2 cell = vec2(max(size, 1.0) * u_px);
    vec2 id = floor(p / cell);
    vec2 local = p - (id + 0.5) * cell;
    vec4 tile = straightAlpha(texture2D(u_scene, clamp((id + 0.5) * cell / u_resolution, 0.0, 1.0)));
    float hs = max(cell.x * 0.5 - gap * u_px * 0.5, 0.5);
    float d = sdRoundBox(local, vec2(hs), hs * clamp(roundness, 0.0, 1.0));
    float cover = clamp(0.5 - d, 0.0, 1.0);
    return vec4(mix(gapcolor.rgb, tile.rgb, cover), mix(gapcolor.a, tile.a, cover));
}

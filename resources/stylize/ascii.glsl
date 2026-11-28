#include "imes.imeslib/math.glsl"

uniform float size;
uniform vec4 color;
uniform vec4 background;
uniform bool invert;

const float MIN_CELL = 5.0;
const float GLYPH_COUNT = 6.0;
const float GLYPH_GRID = 5.0;

float glyphRow(float g, float r) {
    vec4 top = vec4(0.0);
    float low = 0.0;
    if (g > 4.5) {
        top = vec4(31.0, 31.0, 27.0, 31.0);
        low = 31.0;
    }
    else if (g > 3.5) {
        top = vec4(10.0, 31.0, 10.0, 31.0);
        low = 10.0;
    }
    else if (g > 2.5) {
        top = vec4(4.0, 4.0, 31.0, 4.0);
        low = 4.0;
    }
    else if (g > 1.5) {
        top = vec4(0.0, 4.0, 0.0, 4.0);
    }
    else if (g > 0.5) {
        low = 4.0;
    }
    if (r > 3.5) return low;
    if (r > 2.5) return top.w;
    if (r > 1.5) return top.z;
    if (r > 0.5) return top.y;
    return top.x;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution;
    vec2 cell = vec2(max(size, MIN_CELL) * u_px);
    vec2 id = floor(p / cell);
    vec4 tile = straightAlpha(texture2D(u_scene, clamp((id + 0.5) * cell / u_resolution, 0.0, 1.0)));
    float l = dot(tile.rgb, LUMA);
    if (invert) l = 1.0 - l;
    float g = floor(clamp(l, 0.0, 0.999) * GLYPH_COUNT);
    vec2 local = (p - id * cell) / cell;
    float col = floor(local.x * GLYPH_GRID);
    float row = floor((1.0 - local.y) * GLYPH_GRID);
    float bit = mod(floor(glyphRow(g, row) / pow(2.0, col)), 2.0);
    vec3 ink = color.a > 0.0 ? color.rgb : tile.rgb;
    return vec4(mix(background.rgb, ink, bit), mix(background.a, tile.a, bit));
}

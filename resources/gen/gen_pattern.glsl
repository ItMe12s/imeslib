#include "imes.imeslib/pattern.glsl"

uniform int pattern;
uniform float scale;
uniform float angle;
uniform vec2 speed;
uniform float width;
uniform vec4 color;
uniform vec4 backgroundcolor;
uniform float amount;

const float SPIRAL_TURNS = 3.0;
const float MIN_RING_RADIUS = 0.02;
const float FADE_NEAR = 1.0;
const float FADE_FAR = 3.0;

float tri(float x) {
    return abs(mod(x, 2.0) - 1.0) * 2.0 - 1.0;
}

float patternMask(vec2 p, vec2 raw, float aa) {
    if (pattern == 0) {
        float sx = smoothstep(-2.0 * aa, 2.0 * aa, tri(p.x + 0.5));
        float sy = smoothstep(-2.0 * aa, 2.0 * aa, tri(p.y + 0.5));
        return sx + sy - 2.0 * sx * sy;
    }
    if (pattern == 1) return stripes(p.x, width, aa);
    if (pattern == 2) return gridLines(p, width * 0.5, aa);
    if (pattern == 3) return dots(p, width * 0.5, aa);
    if (pattern == 4) return zigzag(p, width * 0.5, aa);
    float r = length(raw);
    float phase = speed.x * u_time;
    if (pattern == 5) return stripes(r - phase, width, aa);
    if (pattern == 6) return stripes(r - SPIRAL_TURNS * (angleOf(raw) / TAU + phase), width, aa);
    if (pattern == 7) {
        float rays = max(floor(scale * 2.0), 2.0);
        float aaA = aa * rays / (TAU * max(r, MIN_RING_RADIUS));
        return sunburst(rot2(-phase) * raw, rays, width, aaA);
    }
    if (pattern == 8) return fill(hexCell(p).z - width * 0.25, aa);
    if (pattern == 9) return truchet(p, width * 0.5, aa);
    if (pattern == 10) return brick(vec2(p.x * 0.5, p.y), width * 0.15, aa).z;
    return fill(voronoiEdge(p).y - width * 0.15, aa);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 raw = (uv - u_anchor) * u_resolution / u_resolution.y * scale;
    vec2 rr = rot2(radians(angle)) * raw;
    vec2 p = rr - speed * u_time;
    float aa = scale / u_resolution.y;
    float fade = smoothstep(FADE_NEAR, FADE_FAR, u_resolution.y / scale);
    float m = mix(width * 0.5, patternMask(p, rr, aa), fade);
    vec4 g = vec4(color.rgb, 1.0) * color.a * m;
    g = g + vec4(backgroundcolor.rgb, 1.0) * backgroundcolor.a * (1.0 - g.a);
    float k = g.a * clamp(amount, 0.0, 1.0);
    return vec4(mix(scene.rgb, g.rgb / max(g.a, 0.0001), k), scene.a);
}

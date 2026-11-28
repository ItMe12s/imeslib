#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sdf.glsl"
#include "imes.imeslib/shape.glsl"

uniform float radius;
uniform float rings;
uniform float points;
uniform float speed;
uniform vec4 color;
uniform float glow;
uniform float width;
uniform float amount;

const float TICK_COUNT = 72.0;
const float TICK_DUTY = 0.2;
const float CELL_GRID = 3.0;
const float CELL_MARGIN = 0.22;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution;
    float r = length(p);
    float rg = rings * u_px;
    float sp = radians(speed) * u_time;
    float r0 = max(radius * u_px, 4.0);
    float r1 = max(r0 - rg, 2.0);
    float r2 = max(r0 - 2.0 * rg, 1.0);
    float w = max(width * u_px, 0.5);
    float aa = 1.0;

    float d0 = abs(r - r0) - 0.5 * w;
    float d1 = abs(r - r1) - 0.5 * w;
    float d2 = abs(r - r2) - 0.5 * w;
    float dmin = min(d0, min(d1, d2));

    vec2 po = rot2(sp) * p;
    float tickR = r0 + 0.3 * rg;
    float ticks = dashRing(po, tickR, 0.4 * rg, TICK_COUNT, TICK_DUTY, aa);
    dmin = min(dmin, abs(r - tickR) - 0.2 * rg + 6.0 * (1.0 - ticks));

    float n = max(floor(points), 3.0);
    float ratio = max(cos(TAU / n) / cos(PI / n), 0.25);
    vec2 ps = rot2(-sp * 0.5) * p;
    float ds = abs(sdStar(ps, r2, n, ratio)) - 0.5 * w;
    dmin = min(dmin, ds);

    vec2 pr = rot2(-sp) * p;
    float bandH = r0 - r1;
    float rb = 0.5 * (r0 + r1);
    float nc = max(floor(TAU * rb / max(0.8 * bandH, 1.0)), 6.0);
    float t = angleOf(pr) / TAU + 0.5;
    float cx = mod(floor(t * nc), nc);
    vec2 lc = vec2(fract(t * nc), clamp((r - r1) / max(bandH, 1.0), 0.0, 1.0));
    vec2 sub = floor(lc * CELL_GRID);
    vec2 sf = fract(lc * CELL_GRID);
    float on = step(0.5, hash12(vec2(cx, sub.x + CELL_GRID * sub.y + 7.0)));
    float cell = step(0.2, hash12(vec2(cx, 31.0)));
    float box = step(CELL_MARGIN, sf.x) * step(sf.x, 1.0 - CELL_MARGIN) * step(CELL_MARGIN, sf.y) *
        step(sf.y, 1.0 - CELL_MARGIN);
    float inBand = step(r1 + w, r) * step(r, r0 - w);
    float band = on * cell * box * inBand;

    float line = max(max(fill(d0, aa), fill(d1, aa)), max(fill(d2, aa), fill(ds, aa)));
    line = max(line, max(ticks, band));
    float g = glow * glowExp(dmin, 0.12, aa);
    float m = clamp(max(line, g), 0.0, 1.0) * clamp(amount, 0.0, 1.0) * color.a;
    return vec4(scene.rgb + color.rgb * m, max(scene.a, m));
}

#include "imes.imeslib/shape.glsl"

uniform int shape;
uniform vec2 size;
uniform float rounding;
uniform float count;
uniform float angle;
uniform float rotation;
uniform vec4 fillcolor;
uniform vec4 strokecolor;
uniform float strokewidth;
uniform float glow;
uniform vec4 glowcolor;
uniform vec2 shadow;
uniform vec4 shadowcolor;
uniform float blur;
uniform float amount;

const float STAR_RATIO = 0.45;
const float ARC_APERTURE = 1.6;
const float HEART_SCALE = 0.85;
const float MIN_BAND = 2.0;
const float GLOW_FALLOFF = 3.0;

float shapeDist(vec2 p, vec2 h) {
    float m = min(h.x, h.y);
    float band = 0.5 * max(rounding, MIN_BAND);
    if (shape == 0) return sdCircle(p, m);
    if (shape == 1) return sdBox(p, h);
    if (shape == 2) return sdRoundBox(p, h, min(rounding, m));
    if (shape == 3) return sdTriangle(p, vec2(-h.x, -h.y), vec2(h.x, -h.y), vec2(0.0, h.y));
    if (shape == 4) return sdNGon(p, m, max(floor(count), 3.0));
    if (shape == 5) return sdStar(p, m, max(floor(count), 3.0), STAR_RATIO);
    if (shape == 6) return sdHeart(p, m * HEART_SCALE);
    if (shape == 7) return sdRing(p, m - band, band);
    if (shape == 8) return sdArc(p, ARC_APERTURE, m - band, band);
    if (shape == 9) return sdCross(p, vec2(h.x, 0.3 * m));
    if (shape == 10) return sdRoundedX(p, 0.8 * m, 0.16 * m);
    if (shape == 11) return sdMoon(p, 0.45 * m, m, 0.8 * m);
    if (shape == 12) {
        float hx = min(h.x, 0.95 * h.y);
        float r = (h.y * h.y + hx * hx) / (2.0 * hx);
        return sdVesica(p, r, r - hx);
    }
    float ra = h.x;
    float rb = 0.5 * h.x;
    float eh = max(2.0 * h.y - ra - rb, 1.0);
    return sdEgg(p + vec2(0.0, 0.5 * (eh + rb - ra)), eh, ra, rb);
}

vec4 layer(vec4 c, float m) {
    return vec4(c.rgb, 1.0) * c.a * m;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float aa = 1.0 / u_px;
    vec2 h = max(size * 0.5, vec2(1.0));
    float a = radians(angle + rotation * u_time);
    vec2 q = rot2(-a) * p;
    float d = shapeDist(q, h);
    vec4 g = vec4(0.0);
    if (shadowcolor.a > 0.0) {
        float ds = shapeDist(rot2(-a) * (p - shadow), h);
        g = layer(shadowcolor, dropShadow(ds, blur, aa));
    }
    if (glow > 0.0) g = over(layer(glowcolor, glowExp(d, GLOW_FALLOFF / glow, aa)), g);
    g = over(layer(fillcolor, fill(d, aa)), g);
    if (strokewidth > 0.0) g = over(layer(strokecolor, stroke(d, strokewidth, aa)), g);
    float k = g.a * clamp(amount, 0.0, 1.0);
    return vec4(mix(scene.rgb, g.rgb / max(g.a, 0.0001), k), scene.a);
}

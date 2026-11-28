#include "imes.imeslib/color.glsl"
#include "imes.imeslib/hash.glsl"

uniform float rate;
uniform float brush;
uniform float radius;
uniform float walls;
uniform float reset;

vec4 cellAt(vec2 c) {
    if (c.x < 0.0 || c.y < 0.0 || c.x >= u_resolution.x || c.y >= u_resolution.y)
        return vec4(1.0, 0.0, 0.0, 1.0);
    return texture2D(u_prev, (c + 0.5) * u_texel);
}

bool isEmpty(vec4 v) {
    return v.r < 0.25;
}

bool isSand(vec4 v) {
    return v.r > 0.25 && v.r < 0.75;
}

void swap2(inout vec4 a, inout vec4 b) {
    vec4 t = a;
    a = b;
    b = t;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 pv = texture2D(u_prev, uv);
    if (pv.a < 0.5 || reset > 0.5)
        return vec4(step(walls, luma(scene.rgb) * scene.a), 0.0, 0.0, 1.0);
    if (fract(u_time * rate) >= u_delta * rate) return pv;
    vec2 c = floor(uv * u_resolution);
    float p = pv.b > 0.5 ? 1.0 : 0.0;
    vec2 o = 2.0 * floor((c + p) * 0.5) - p;
    vec4 bl = cellAt(o);
    vec4 br = cellAt(o + vec2(1.0, 0.0));
    vec4 tl = cellAt(o + vec2(0.0, 1.0));
    vec4 tr = cellAt(o + vec2(1.0, 1.0));
    float t = mod(floor(u_time * rate), 509.0);
    float h = hash12(o + vec2(t * 3.17, t * 1.31));
    if (isEmpty(bl) && isEmpty(br)) {
        if (isSand(tl) && isEmpty(tr) && h < 0.5) swap2(tl, br);
        else if (isSand(tr) && isEmpty(tl) && h >= 0.5) swap2(tr, bl);
    }
    if (isSand(tl) && isEmpty(bl)) swap2(tl, bl);
    if (isSand(tr) && isEmpty(br)) swap2(tr, br);
    if (isSand(tl) && !isEmpty(bl) && isEmpty(br)) swap2(tl, br);
    else if (isSand(tr) && !isEmpty(br) && isEmpty(bl)) swap2(tr, bl);
    vec2 l = c - o;
    vec4 outc = l.y < 0.5 ? (l.x < 0.5 ? bl : br) : (l.x < 0.5 ? tl : tr);
    if (brush > 0.0 && isEmpty(outc)) {
        float d = length((uv - u_anchor) * u_resolution) / u_px;
        if (d < radius && hash12(c + vec2(t * 7.7, t * 3.3)) < brush * 0.35)
            outc = vec4(0.5, hash12(c * 1.7 + vec2(5.3, t)), 0.0, 1.0);
    }
    return vec4(outc.r, outc.g, 1.0 - p, 1.0);
}

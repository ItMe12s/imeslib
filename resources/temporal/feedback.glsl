#include "imes.imeslib/color.glsl"

uniform float decay;
uniform float zoom;
uniform float angle;
uniform float hue;
uniform int mode;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    float a = radians(angle) * u_delta;
    float z = perFrame(zoom);
    float c = cos(a);
    float s = sin(a);
    vec2 p = (uv - u_anchor) * asp;
    p = vec2(c * p.x - s * p.y, s * p.x + c * p.y) / z;
    vec2 q = u_anchor + p / asp;
    vec4 pv = prevAt(q);
    pv.rgb = hueRotate(pv.rgb, radians(hue) * u_delta);
    pv.a *= step(0.0, q.x) * step(q.x, 1.0) * step(0.0, q.y) * step(q.y, 1.0);
    float d = perFrame(decay);
    vec4 sp = premul(scene);
    vec4 pp = premul(pv);
    vec4 o;
    if (mode == 1) {
        vec4 diff = pp - sp;
        o = sp + sign(diff) * max(abs(diff) * d - QUANT, 0.0);
    }
    else {
        o = max(sp, max(pp * d - QUANT, 0.0));
    }
    return unpremul(o);
}

#include "imes.imeslib/color.glsl"

uniform float decay;
uniform float zoom;
uniform float angle;
uniform float hue;
uniform int mode;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    float a = radians(angle) * u_delta;
    float z = pow(max(zoom, 0.0001), u_delta * 60.0);
    float c = cos(a);
    float s = sin(a);
    vec2 p = (uv - u_anchor) * asp;
    p = vec2(c * p.x - s * p.y, s * p.x + c * p.y) / z;
    vec2 q = u_anchor + p / asp;
    vec4 pv = prevAt(q);
    pv.rgb = hueRotate(pv.rgb, radians(hue) * u_delta);
    pv.a *= step(0.0, q.x) * step(q.x, 1.0) * step(0.0, q.y) * step(q.y, 1.0);
    float d = pow(max(decay, 0.0001), u_delta * 60.0);
    vec4 sp = vec4(scene.rgb * scene.a, scene.a);
    vec4 pp = vec4(pv.rgb * pv.a, pv.a);
    vec4 o;
    if (mode == 1) {
        vec4 diff = pp - sp;
        o = sp + sign(diff) * max(abs(diff) * d - 1.0 / 255.0, 0.0);
    }
    else {
        o = max(sp, max(pp * d - 1.0 / 255.0, 0.0));
    }
    return vec4(min(o.rgb, o.a) / max(o.a, 0.0001), o.a);
}

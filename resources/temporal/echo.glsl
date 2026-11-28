#include "imes.imeslib/color.glsl"

uniform float rate;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float r = max(rate, 0.0001);
    vec4 pv = prevAt(uv);
    if (fract(u_time * r) >= u_delta * r) return pv;
    vec4 sp = premul(scene);
    vec4 pp = premul(pv);
    vec4 diff = pp - sp;
    vec4 o = sp + sign(diff) * max(abs(diff) * amount - QUANT, 0.0);
    return unpremul(o);
}

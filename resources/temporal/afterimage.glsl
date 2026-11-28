#include "imes.imeslib/color.glsl"

uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 pv = prevAt(uv);
    float k = perFrame(clamp(amount, 0.0, 1.0));
    vec4 sp = premul(scene);
    vec4 pp = premul(pv);
    vec4 diff = pp - sp;
    vec4 o = sp + sign(diff) * max(abs(diff) * k - QUANT, 0.0);
    return unpremul(o);
}

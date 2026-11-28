#include "imes.imeslib/color.glsl"

uniform float decay;
uniform int mode;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 pv = prevAt(uv);
    float d = perFrame(decay);
    vec4 pp = max(premul(pv) * d - QUANT, 0.0);
    vec4 sp = premul(scene);
    vec4 o = mode == 1 ? min(sp + pp, 1.0) : max(sp, pp);
    return unpremul(o);
}

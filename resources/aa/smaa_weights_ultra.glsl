#define SMAA_MAX_SEARCH_STEPS 32
#define SMAA_MAX_SEARCH_STEPS_DIAG 16
#include "imes.imeslib/smaa_weights_core.glsl"

vec4 effect(vec4 scene, vec2 uv) {
    vec4 w = smaaWeights(uv);
    if (!u_transparent) return w;
    float a = 0.5 + 0.5 * w.a;
    return vec4(w.rgb / a, a);
}

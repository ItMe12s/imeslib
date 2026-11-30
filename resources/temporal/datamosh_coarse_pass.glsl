#include "imes.imeslib/datamosh_common.glsl"

vec4 effect(vec4 scene, vec2 uv) {
    vec4 cur = patchOf(u_scene, uv);
    vec3 best = vec3(0.0, 0.0, patchCost(cur, uv, vec2(0.0)));
    best = refine(cur, uv, best, 2.0);
    best = refine(cur, uv, best, 1.0);
    return vec4(best.xy / COARSE * 0.5 + 0.5, 0.0, 1.0);
}

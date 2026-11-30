#include "imes.imeslib/datamosh_common.glsl"

uniform sampler2D u_small;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = (scene.rg - 0.5) * 2.0 * COARSE;
    vec4 cur = patchOf(u_small, uv);
    vec3 best = vec3(base, patchCost(cur, uv, base));
    best = refine(cur, uv, best, 0.5);
    best = refine(cur, uv, best, 0.25);
    return vec4(best.xy / FINE * 0.5 + 0.5, 0.0, 1.0);
}

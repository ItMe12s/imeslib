#include "imes.imeslib/color.glsl"

const float COARSE = 3.0;
const float FINE = 3.75;
const float BIAS = 0.01;

vec4 patchOf(sampler2D tex, vec2 uv) {
    vec2 t = u_texel * 0.5;
    return vec4(
        luma(texture2D(tex, uv + vec2(-t.x, -t.y)).rgb),
        luma(texture2D(tex, uv + vec2(t.x, -t.y)).rgb),
        luma(texture2D(tex, uv + vec2(-t.x, t.y)).rgb),
        luma(texture2D(tex, uv + vec2(t.x, t.y)).rgb)
    );
}

float patchCost(vec4 cur, vec2 uv, vec2 d) {
    vec4 old = patchOf(u_prev, uv + d * u_texel);
    return dot(abs(cur - old), vec4(1.0)) + BIAS * length(d);
}

// from is vec3(vector, cost), tries the 8 neighbours at the given size
vec3 refine(vec4 cur, vec2 uv, vec3 from, float size) {
    vec3 best = from;
    for (int y = -1; y <= 1; y++) {
        for (int x = -1; x <= 1; x++) {
            if (x == 0 && y == 0) continue;
            vec2 d = from.xy + vec2(float(x), float(y)) * size;
            float cost = patchCost(cur, uv, d);
            if (cost < best.z) best = vec3(d, cost);
        }
    }
    return best;
}

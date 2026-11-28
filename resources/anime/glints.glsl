#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sdf.glsl"

uniform float density;
uniform float size;
uniform float scale;
uniform float speed;
uniform vec4 color;
uniform int layers;
uniform bool bright;
uniform float threshold;
uniform float amount;

const vec2 LAYER_SHIFT = vec2(0.37, 0.71);
const float LAYER_SEED = 11.7;
const float STAR_RATIO = 0.16;
const float BRIGHT_SOFT = 0.05;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution;
    vec3 acc = vec3(0.0);
    float cover = 0.0;
    for (int l = 0; l < 2; l++) {
        if (l >= layers) break;
        float k = float(l);
        vec2 shift = k * LAYER_SHIFT;
        float cell = u_resolution.y / max(scale * (1.0 + 0.9 * k), 1.0);
        float sz = min(size * u_px * (1.0 - 0.35 * k), 0.47 * cell);
        vec2 q = p / cell + shift;
        vec2 id = floor(q);
        vec2 f = fract(q) - 0.5;
        float seed = LAYER_SEED * k;
        float on = step(hash12(id + seed), density);
        vec2 c = (hash22(id + seed + 5.0) - 0.5) * (1.0 - 2.0 * sz / cell);
        float phase = TAU * hash12(id + seed + 9.0);
        float tw = 0.5 + 0.5 * sin(u_time * speed + phase);
        vec2 lp = (f - c) * cell;
        float rr = max(sz * tw, 0.5);
        float star = 1.0 - smoothstep(-1.0, 1.0, sdStar(lp, rr, 4.0, STAR_RATIO));
        float core = 0.7 * exp(-length(lp) / max(0.25 * rr, 0.5)) * tw;
        float s = max(star, core) * on;
        if (bright) {
            vec2 cuv = (id + 0.5 + c - shift) * cell / u_resolution;
            float l0 = dot(sceneAt(clamp(cuv, 0.0, 1.0)).rgb, LUMA);
            s *= smoothstep(threshold - BRIGHT_SOFT, threshold + BRIGHT_SOFT, l0);
        }
        acc += color.rgb * s;
        cover = max(cover, s);
    }
    float m = clamp(amount, 0.0, 1.0) * color.a;
    return vec4(scene.rgb + acc * m, max(scene.a, clamp(cover * m, 0.0, 1.0)));
}

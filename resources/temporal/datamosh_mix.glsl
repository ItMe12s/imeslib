#include "imes.imeslib/datamosh_common.glsl"

uniform float strength;
uniform float leak;
uniform float keyframe;

vec4 effect(vec4 motion, vec2 uv) {
    vec4 clean = straightAlpha(texture2D(u_input, uv));
    if (!u_transparent) clean.a = 1.0;
    vec2 d = (motion.rg - 0.5) * 2.0 * FINE * strength * u_sceneTexel;
    vec2 at = (floor((uv + d) * u_resolution) + 0.5) / u_resolution;
    vec4 old = prevAt(clamp(at, 0.0, 1.0));
    if (old.a < 0.01) return clean;
    float key = keyframe > 0.0 ? step(mod(u_time, keyframe), u_delta) : 0.0;
    float k = max(key, 1.0 - perFrame(1.0 - leak));
    vec4 from = premul(old);
    vec4 diff = premul(clean) - from;
    vec4 move = sign(diff) * min(max(abs(diff * k), QUANT), abs(diff)) * step(0.0001, k);
    return unpremul(from + move);
}

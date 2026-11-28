#include "imes.imeslib/color.glsl"

uniform float threshold;
uniform float knee;

vec4 tap(vec2 uv, float x, float y) {
    return texture2D(u_scene, uv + vec2(x, y) * u_sceneTexel);
}

vec4 group(vec4 sum, float weight) {
    vec3 c = straightAlpha(sum).rgb;
    c *= softKnee(c, threshold, knee);
    float w = weight / (1.0 + luma(c));
    return vec4(c * w, w);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 a = tap(uv, -2.0, -2.0);
    vec4 b = tap(uv, 0.0, -2.0);
    vec4 c = tap(uv, 2.0, -2.0);
    vec4 d = tap(uv, -2.0, 0.0);
    vec4 e = tap(uv, 0.0, 0.0);
    vec4 f = tap(uv, 2.0, 0.0);
    vec4 g = tap(uv, -2.0, 2.0);
    vec4 h = tap(uv, 0.0, 2.0);
    vec4 i = tap(uv, 2.0, 2.0);
    vec4 j = tap(uv, -1.0, -1.0);
    vec4 k = tap(uv, 1.0, -1.0);
    vec4 l = tap(uv, -1.0, 1.0);
    vec4 m = tap(uv, 1.0, 1.0);
    vec4 sum = group((j + k + l + m) * 0.25, 0.5);
    sum += group((a + b + d + e) * 0.25, 0.125);
    sum += group((b + c + e + f) * 0.25, 0.125);
    sum += group((d + e + g + h) * 0.25, 0.125);
    sum += group((e + f + h + i) * 0.25, 0.125);
    return vec4(sum.rgb / max(sum.a, 0.0001), 1.0);
}

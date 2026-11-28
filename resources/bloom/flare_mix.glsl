#include "imes.imeslib/color.glsl"

uniform float strength;
uniform float lens;
uniform vec4 tint;

vec3 tap(vec2 uv, float x, float y) {
    return texture2D(u_scene, uv + vec2(x, y) * u_sceneTexel).rgb;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec3 sum = tap(uv, 0.0, 0.0) * 0.25;
    sum += (tap(uv, -1.0, 0.0) + tap(uv, 1.0, 0.0) + tap(uv, 0.0, -1.0) + tap(uv, 0.0, 1.0)) * 0.125;
    sum +=
        (tap(uv, -1.0, -1.0) + tap(uv, 1.0, -1.0) + tap(uv, -1.0, 1.0) + tap(uv, 1.0, 1.0)) * 0.0625;
    float t = length(uv - vec2(0.5)) * 1.41421356;
    vec3 gradient = palette(t, vec3(0.6), vec3(0.4), vec3(1.0), vec3(0.0, 0.33, 0.67));
    vec3 glow = sum * mix(vec3(1.0), gradient, lens) * strength * tint.rgb;
    vec4 base = straightAlpha(texture2D(u_input, uv));
    float a = max(base.a, min(max(glow.r, max(glow.g, glow.b)), 1.0));
    return vec4((base.rgb * base.a + glow) / max(a, 0.0001), a);
}

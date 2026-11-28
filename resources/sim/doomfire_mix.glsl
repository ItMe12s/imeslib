#include "imes.imeslib/simlib.glsl"

uniform float amount;

vec3 firePalette(float h) {
    vec3 c = mix(vec3(0.03, 0.0, 0.0), vec3(0.5, 0.05, 0.02), clamp(h / 9.0, 0.0, 1.0));
    c = mix(c, vec3(0.88, 0.28, 0.03), clamp((h - 9.0) / 9.0, 0.0, 1.0));
    c = mix(c, vec3(0.98, 0.62, 0.12), clamp((h - 18.0) / 9.0, 0.0, 1.0));
    c = mix(c, vec3(1.0, 0.93, 0.45), clamp((h - 27.0) / 6.0, 0.0, 1.0));
    return mix(c, vec3(1.0), clamp((h - 33.0) / 3.0, 0.0, 1.0));
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 c = (floor(uv / u_sceneTexel) + 0.5) * u_sceneTexel;
    float h = floor(texture2D(u_scene, c).r * 36.0 + 0.5);
    vec4 base = straightAlpha(texture2D(u_input, uv));
    return simOver(base, firePalette(h), min(h / 5.0, 1.0) * amount);
}

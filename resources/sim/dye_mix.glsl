#include "imes.imeslib/simlib.glsl"

uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 base = straightAlpha(texture2D(u_input, uv));
    float a = max(max(scene.r, scene.g), scene.b);
    return simOver(base, scene.rgb / max(a, 1.0 / 255.0), a * amount);
}

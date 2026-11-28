#include "imes.imeslib/hash.glsl"

uniform float density;
uniform float decay;
uniform float weight;

const int STEPS = 40;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 stride = (uv - u_anchor) * density / float(STEPS);
    vec2 pos = uv - stride * hash12(uv * u_resolution);
    vec3 sum = vec3(0.0);
    float illum = 1.0;
    for (int i = 0; i < STEPS; i++) {
        pos -= stride;
        sum += texture2D(u_scene, pos).rgb * illum * weight;
        illum *= decay;
    }
    return vec4(sum, 1.0);
}

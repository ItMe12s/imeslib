#include "imes.imeslib/dither.glsl"

uniform vec2 direction;
uniform float strength;
uniform float trail;

const int TAPS = 16;

vec4 effect(vec4 scene, vec2 uv) {
    float jitter = ign(uv * u_resolution);
    vec4 sum = vec4(0.0);
    float total = 0.0;
    for (int i = 0; i < TAPS; i++) {
        float u = (float(i) + jitter) / float(TAPS);
        float w = mix(1.0, u, trail);
        sum += texture2D(u_scene, uv + direction * strength * (0.5 - u)) * w;
        total += w;
    }
    return straightAlpha(sum / total);
}

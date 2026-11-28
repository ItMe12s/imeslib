#include "imes.imeslib/dither.glsl"

uniform float progress;
uniform float zoom;
uniform float blur;

const int TAPS = 8;
const float EASE_POWER = 3.0;

vec4 effect(vec4 scene, vec2 uv) {
    float e = 1.0 - pow(1.0 - clamp(progress, 0.0, 1.0), EASE_POWER);
    float z = zoom * e;
    float j = ign(uv * u_resolution);
    vec2 p = uv - u_anchor;
    vec4 sum = vec4(0.0);
    for (int i = 0; i < TAPS; i++) {
        float t = (float(i) + j) / float(TAPS);
        sum += texture2D(u_scene, u_anchor + p / (1.0 + z * (1.0 - blur * t)));
    }
    return straightAlpha(sum / float(TAPS));
}

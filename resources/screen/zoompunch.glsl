#include "imes.imeslib/dither.glsl"

uniform float progress;
uniform float zoom;
uniform float blur;

vec4 effect(vec4 scene, vec2 uv) {
    float e = 1.0 - pow(1.0 - clamp(progress, 0.0, 1.0), 3.0);
    float z = zoom * e;
    float j = ign(uv * u_resolution);
    vec2 p = uv - u_anchor;
    vec4 sum = vec4(0.0);
    for (int i = 0; i < 8; i++) {
        float t = (float(i) + j) / 8.0;
        sum += texture2D(u_scene, u_anchor + p / (1.0 + z * (1.0 - blur * t)));
    }
    return straightAlpha(sum / 8.0);
}

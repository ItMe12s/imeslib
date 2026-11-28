#include "imes.imeslib/dither.glsl"

uniform float angle;
uniform float focus;
uniform float falloff;

const int TAPS = 16;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 aspect = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 offset = (uv - u_anchor) * aspect;
    float amount = radians(angle) * smoothstep(focus, focus + max(falloff, 0.0001), length(offset));
    float jitter = ign(uv * u_resolution);
    vec4 sum = vec4(0.0);
    for (int i = 0; i < TAPS; i++) {
        float a = amount * ((float(i) + jitter) / float(TAPS) - 0.5);
        float c = cos(a);
        float s = sin(a);
        vec2 p = vec2(c * offset.x - s * offset.y, s * offset.x + c * offset.y);
        sum += texture2D(u_scene, u_anchor + p / aspect);
    }
    return straightAlpha(sum / float(TAPS));
}

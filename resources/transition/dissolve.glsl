#include "imes.imeslib/fbm.glsl"
#include "imes.imeslib/transition_common.glsl"

uniform sampler2D to;
uniform vec4 to_rect;
uniform float progress;
uniform float scale;
uniform float edge;
uniform vec4 edgecolor;
uniform vec4 color;

const float NOISE_OCTAVES = 4.0;

vec4 effect(vec4 scene, vec2 uv) {
    if (progress <= 0.0) return scene;
    vec4 dest = transitionTarget(to, to_rect, uv, color);
    if (progress >= 1.0) return dest;

    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    float v = fbm(uv * asp * scale, NOISE_OCTAVES);
    float pe = progress * (1.0 + edge);
    vec4 outc = v < pe - edge ? dest : scene;
    if (edge > 0.0 && v >= pe - edge && v < pe) {
        float glow = (1.0 - (v - (pe - edge)) / edge) * edgecolor.a;
        outc = vec4(mix(outc.rgb, edgecolor.rgb, glow), max(outc.a, glow));
    }
    return outc;
}

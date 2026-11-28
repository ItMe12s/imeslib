#include "imes.imeslib/stylize_common.glsl"

uniform vec2 thresholds;
uniform float tone;
uniform float frequency;
uniform float angle;
uniform float linewidth;
uniform float linestrength;
uniform vec4 ink;
uniform vec4 paper;
uniform float amount;

const float TONE_SOFT = 0.02;

vec4 effect(vec4 scene, vec2 uv) {
    float l = dot(scene.rgb, LUMA);
    float black = 1.0 - smoothstep(thresholds.x - TONE_SOFT, thresholds.x + TONE_SOFT, l);
    float gray = smoothstep(thresholds.x - TONE_SOFT, thresholds.x + TONE_SOFT, l) *
        (1.0 - smoothstep(thresholds.y - TONE_SOFT, thresholds.y + TONE_SOFT, l));

    float freq = max(frequency, 2.0) * u_px;
    float a = radians(angle);
    float s = sin(a);
    float c = cos(a);
    vec2 pix = uv * u_resolution;
    vec2 q = vec2(c * pix.x + s * pix.y, -s * pix.x + c * pix.y) / freq;
    float dotCover = halftoneDot(q, clamp(tone, 0.0, 1.0), 0.5 / freq);

    vec2 o = u_sceneTexel * linewidth * u_px;
    float line = smoothstep(0.25, 0.75, length(sobelAt(uv, o)) * linestrength);

    float cover = max(max(black, gray * dotCover), line);
    vec3 rgb = mix(paper.rgb, ink.rgb, cover);
    return vec4(mix(scene.rgb, rgb, amount), scene.a);
}

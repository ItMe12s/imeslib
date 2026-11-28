#include "imes.imeslib/fbm.glsl"
#include "imes.imeslib/stylize_common.glsl"

uniform float wobble;
uniform float strength;
uniform float linewidth;
uniform float hatch;
uniform float spacing;
uniform vec4 paper;
uniform vec4 pencil;
uniform float amount;

const float WOBBLE_FPS = 12.0;
const float WOBBLE_SCALE = 64.0;

float hatchLine(vec2 pix, vec2 dir, float gap) {
    float dpx = abs(fract(dot(pix, dir) / gap + 0.5) - 0.5) * gap;
    return 1.0 - smoothstep(0.0, 1.0, dpx);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 pix = uv * u_resolution;
    float frame = floor(u_time * WOBBLE_FPS);
    vec2 np = pix / WOBBLE_SCALE + vec2(frame * 7.31, frame * 3.17);
    vec2 n = vec2(fbm(np, 2.0), fbm(np + vec2(5.2, 1.3), 2.0)) - 0.5;
    vec2 wuv = uv + n * 2.0 * wobble * u_px / u_resolution;
    vec2 wpix = wuv * u_resolution;

    vec2 o = u_sceneTexel * linewidth * u_px;
    float edge = smoothstep(0.05, 0.6, length(sobelAt(wuv, o)) * strength);

    float l = dot(sceneAt(wuv).rgb, LUMA);
    float gap = max(spacing, 2.0) * u_px;
    float h1 = hatchLine(wpix, vec2(SQRT1_2, SQRT1_2), gap) * (1.0 - smoothstep(0.35, 0.75, l));
    float h2 = hatchLine(wpix, vec2(SQRT1_2, -SQRT1_2), gap) * (1.0 - smoothstep(0.15, 0.5, l));
    float h3 = hatchLine(wpix, vec2(1.0, 0.0), gap * 1.3) * (1.0 - smoothstep(0.05, 0.3, l));
    float dark = clamp(max(edge, max(h1, max(h2, h3)) * hatch), 0.0, 1.0);

    vec3 rgb = mix(paper.rgb, pencil.rgb, dark * pencil.a);
    return vec4(mix(scene.rgb, rgb, amount), scene.a);
}

#include "imes.imeslib/fbm.glsl"

uniform float wobble;
uniform float strength;
uniform float linewidth;
uniform float hatch;
uniform float spacing;
uniform vec4 paper;
uniform vec4 pencil;
uniform float amount;

float lumaAt(vec2 p) {
    return dot(texture2D(u_scene, p).rgb, vec3(0.2126, 0.7152, 0.0722));
}

float hatchLine(vec2 pix, vec2 dir, float gap) {
    float dpx = abs(fract(dot(pix, dir) / gap + 0.5) - 0.5) * gap;
    return 1.0 - smoothstep(0.0, 1.0, dpx);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 pix = uv * u_resolution;
    float frame = floor(u_time * 12.0);
    vec2 np = pix / 64.0 + vec2(frame * 7.31, frame * 3.17);
    vec2 n = vec2(fbm(np, 2.0), fbm(np + vec2(5.2, 1.3), 2.0)) - 0.5;
    vec2 wuv = uv + n * 2.0 * wobble * u_px / u_resolution;
    vec2 wpix = wuv * u_resolution;

    vec2 o = u_sceneTexel * linewidth * u_px;
    float tl = lumaAt(wuv + vec2(-o.x, o.y));
    float t = lumaAt(wuv + vec2(0.0, o.y));
    float tr = lumaAt(wuv + o);
    float le = lumaAt(wuv + vec2(-o.x, 0.0));
    float ri = lumaAt(wuv + vec2(o.x, 0.0));
    float bl = lumaAt(wuv - o);
    float b = lumaAt(wuv + vec2(0.0, -o.y));
    float br = lumaAt(wuv + vec2(o.x, -o.y));
    float gx = (tr + 2.0 * ri + br) - (tl + 2.0 * le + bl);
    float gy = (tl + 2.0 * t + tr) - (bl + 2.0 * b + br);
    float edge = smoothstep(0.05, 0.6, length(vec2(gx, gy)) * strength);

    float l = dot(sceneAt(wuv).rgb, vec3(0.2126, 0.7152, 0.0722));
    float gap = max(spacing, 2.0) * u_px;
    float h1 = hatchLine(wpix, vec2(0.70710678, 0.70710678), gap) * (1.0 - smoothstep(0.35, 0.75, l));
    float h2 = hatchLine(wpix, vec2(0.70710678, -0.70710678), gap) * (1.0 - smoothstep(0.15, 0.5, l));
    float h3 = hatchLine(wpix, vec2(1.0, 0.0), gap * 1.3) * (1.0 - smoothstep(0.05, 0.3, l));
    float dark = clamp(max(edge, max(h1, max(h2, h3)) * hatch), 0.0, 1.0);

    vec3 rgb = mix(paper.rgb, pencil.rgb, dark * pencil.a);
    return vec4(mix(scene.rgb, rgb, amount), scene.a);
}

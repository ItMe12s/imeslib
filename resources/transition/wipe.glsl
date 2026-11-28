#include "imes.imeslib/transition_common.glsl"

uniform sampler2D to;
uniform vec4 to_rect;
uniform float progress;
uniform int mode;
uniform float angle;
uniform float softness;
uniform vec4 edgecolor;
uniform float edge;
uniform vec4 color;

const float EDGE_FADE = 0.05;

vec4 effect(vec4 scene, vec2 uv) {
    if (progress <= 0.0) return scene;
    vec4 dest = transitionTarget(to, to_rect, uv, color);
    if (progress >= 1.0) return dest;

    float aspect = u_resolution.x / u_resolution.y;
    vec2 asp = vec2(aspect, 1.0);
    vec2 p = (uv - u_anchor) * asp;
    vec2 far = vec2(max(u_anchor.x, 1.0 - u_anchor.x) * aspect, max(u_anchor.y, 1.0 - u_anchor.y));
    float v;
    if (mode == 0) {
        vec2 dir = vec2(cos(radians(angle)), sin(radians(angle)));
        float ext = 0.5 * (abs(dir.x) * aspect + abs(dir.y));
        v = dot((uv - 0.5) * asp, dir) / (2.0 * ext) + 0.5;
    }
    else if (mode == 1) v = length(p) / length(far);
    else if (mode == 2) v = 1.0 - length(p) / length(far);
    else if (mode == 3) v = (abs(p.x) + abs(p.y)) / (far.x + far.y);
    else v = mod(angle - degrees(atan(p.y, p.x)), 360.0) / 360.0;
    v = clamp(v, 0.0, 1.0);

    float soft = max(softness, 0.0001);
    float pe = progress * (1.0 + soft);
    float m = 1.0 - smoothstep(pe - soft, pe, v);
    vec4 outc = mix(scene, dest, m);
    if (edge > 0.0) {
        float gate = smoothstep(0.0, EDGE_FADE, progress) *
            (1.0 - smoothstep(1.0 - EDGE_FADE, 1.0, progress));
        float band =
            (1.0 - smoothstep(0.0, 1.0, abs(v - (pe - 0.5 * soft)) / edge)) * gate * edgecolor.a;
        outc = vec4(mix(outc.rgb, edgecolor.rgb, band), max(outc.a, band));
    }
    return outc;
}

#include "imes.imeslib/math.glsl"

uniform float density;
uniform float width;
uniform vec4 ink;
uniform vec4 paper;
uniform float amount;

const float TIER_SOFT = 0.04;

float hatch(vec2 p, float degrees, float shift) {
    float a = radians(degrees);
    float den = density * u_px;
    float s = dot(p, vec2(-sin(a), cos(a))) / den + shift;
    float d = abs(fract(s + 0.5) - 0.5) * den;
    float w = width * u_px * 0.5;
    return 1.0 - smoothstep(w - 0.5, w + 0.5, d);
}

float tier(float l, float edge) {
    return 1.0 - smoothstep(edge - TIER_SOFT, edge + TIER_SOFT, l);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution;
    float l = dot(scene.rgb, LUMA);
    float lines = hatch(p, 45.0, 0.0) * tier(l, 0.8);
    lines = max(lines, hatch(p, -45.0, 0.25) * tier(l, 0.6));
    lines = max(lines, hatch(p, 0.0, 0.5) * tier(l, 0.4));
    lines = max(lines, hatch(p, 90.0, 0.75) * tier(l, 0.2));
    vec3 drawn = mix(paper.rgb, ink.rgb, lines * ink.a);
    return vec4(mix(scene.rgb, drawn, amount), scene.a);
}

#include "imes.imeslib/color.glsl"

uniform vec4 shadow;
uniform vec4 midtone;
uniform vec4 highlight;
uniform float midpoint;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float y = clamp(luma(scene.rgb), 0.0, 1.0);
    float m = clamp(midpoint, 0.01, 0.99);
    vec3 lo = mix(shadow.rgb, midtone.rgb, smoothstep(0.0, m, y));
    vec3 mapped = mix(lo, highlight.rgb, smoothstep(m, 1.0, y));
    return vec4(mix(scene.rgb, mapped, amount), scene.a);
}

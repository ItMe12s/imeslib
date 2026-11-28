#include "imes.imeslib/noise.glsl"

uniform float progress;
uniform float scale;
uniform float edge;
uniform vec4 edgecolor;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = (local - u_quad.xy) / u_quad.zw;
    float f = 0.65 * snoise(n * scale) + 0.35 * snoise(n * scale * 2.3 + 5.1);
    f = clamp(f * 0.6 + 0.5, 0.0, 1.0);
    float w = max(edge, 0.001);
    float k = f * (1.0 - w) + w - progress * (1.0 + w);
    float glow = (1.0 - smoothstep(0.0, w, k)) * edgecolor.a;
    vec3 c = src.rgb / max(src.a, 0.0001);
    c = mix(c, edgecolor.rgb, glow) + edgecolor.rgb * glow * 0.5;
    float a = src.a * smoothstep(0.0, 0.03, k);
    return vec4(c * a, a);
}

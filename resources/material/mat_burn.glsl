#include "imes.imeslib/noise.glsl"

uniform float progress;
uniform float scale;
uniform float width;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = (local - u_quad.xy) / u_quad.zw;
    float f = 0.65 * snoise(n * scale) + 0.35 * snoise(n * scale * 2.3 + 11.7);
    f = clamp(f * 0.6 + 0.5, 0.0, 1.0);
    float w = max(width, 0.001);
    float k = f * (1.0 - w) + w - progress * (1.0 + w);
    float t = k / w;
    vec3 c = src.rgb / max(src.a, 0.0001);
    c = mix(c, c * 0.12, 1.0 - smoothstep(0.35, 1.0, t));
    float heat = 1.0 - smoothstep(0.0, 0.45, t);
    vec3 ember = mix(vec3(1.0, 0.22, 0.02), vec3(1.0, 0.9, 0.5), heat * heat);
    c = mix(c, ember, heat);
    float a = src.a * smoothstep(0.0, 0.03, k);
    return vec4(c * a, a);
}

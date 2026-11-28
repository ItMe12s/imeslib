#include "imes.imeslib/color.glsl"
#include "imes.imeslib/hash.glsl"

uniform vec4 color;
uniform float amount;
uniform float size;
uniform float speed;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec3 c = src.rgb / max(src.a, 0.0001);
    float l = luma(c);
    vec3 ice = color.rgb * (0.55 + 0.7 * l);
    c = mix(c, ice, amount);
    vec2 p = (local - u_quad.xy) / max(size, 0.001);
    vec2 cell = floor(p);
    float seed = hash12(cell);
    float on = step(0.9, hash12(cell + vec2(7.3, 2.9)));
    float twinkle = max(sin(u_time * speed + seed * 6.2831853), 0.0);
    float shape = 1.0 - smoothstep(0.0, 0.4, length(fract(p) - 0.5));
    c += vec3(0.85, 0.96, 1.0) * on * twinkle * twinkle * shape * amount;
    return vec4(c * src.a, src.a);
}

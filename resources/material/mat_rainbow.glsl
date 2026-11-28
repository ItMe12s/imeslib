#include "imes.imeslib/color.glsl"
#include "imes.imeslib/mat_common.glsl"

uniform float speed;
uniform float scale;
uniform float saturation;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = matNorm(local, u_quad);
    float hue = fract(u_time * speed + (n.x + n.y) * 0.5 * scale);
    vec3 c = src.rgb / max(src.a, 0.0001);
    float v = max(max(c.r, c.g), c.b);
    return vec4(hsv2rgb(vec3(hue, saturation, v)) * src.a, src.a);
}

#include "imes.imeslib/color.glsl"

uniform vec4 color;
uniform float amount;
uniform float speed;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec3 c = src.rgb / max(src.a, 0.0001);
    float pulse = 0.5 + 0.5 * sin(u_time * speed);
    vec3 sick = color.rgb * (0.35 + 0.9 * luma(c)) * (0.85 + 0.3 * pulse);
    c = mix(c, sick, clamp(amount * (0.8 + 0.2 * pulse), 0.0, 1.0));
    return vec4(c * src.a, src.a);
}

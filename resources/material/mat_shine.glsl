#include "imes.imeslib/mat_common.glsl"

uniform float speed;
uniform float width;
uniform float angle;
uniform vec4 color;
uniform float interval;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = matNorm(local, u_quad);
    float s = matSweep(n, angle);
    float sweep = 1.0 / max(speed, 0.0001);
    float pos = mod(u_time, sweep + interval) * speed;
    float center = pos * (1.0 + 2.0 * width) - width;
    float glint = 1.0 - smoothstep(0.0, width, abs(s - center));
    return vec4(src.rgb + color.rgb * color.a * glint * src.a, src.a);
}

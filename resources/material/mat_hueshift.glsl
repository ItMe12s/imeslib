#include "imes.imeslib/color.glsl"

uniform float hue;
uniform float saturation;
uniform float brightness;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec3 c = src.rgb / max(src.a, 0.0001);
    c = hueRotate(c, radians(hue));
    c = mix(vec3(luma(c)), c, saturation) * brightness;
    return vec4(clamp(c, 0.0, 1.0) * src.a, src.a);
}

#include "imes.imeslib/color.glsl"

uniform sampler2D u_blur;
uniform float center;
uniform float width;
uniform float falloff;
uniform float angle;
uniform float saturation;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 base = straightAlpha(texture2D(u_input, uv));
    vec4 blur = straightAlpha(texture2D(u_blur, uv));
    float a = radians(angle);
    vec2 axis = vec2(-sin(a), cos(a));
    vec2 p = (uv - 0.5) * vec2(u_resolution.x / u_resolution.y, 1.0);
    float d = abs(dot(p, axis) + 0.5 - center);
    float mask = smoothstep(width * 0.5, width * 0.5 + max(falloff, 0.0001), d);
    vec4 c = mix(base, blur, mask);
    return vec4(max(mix(vec3(luma(c.rgb)), c.rgb, saturation), 0.0), c.a);
}

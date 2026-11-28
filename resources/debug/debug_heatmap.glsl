#include "imes.imeslib/color.glsl"

uniform float contrast;

vec4 effect(vec4 scene, vec2 uv) {
    float t = clamp((luma(scene.rgb) - 0.5) * contrast + 0.5, 0.0, 1.0) * 4.0;
    vec3 c = mix(vec3(0.0, 0.0, 0.4), vec3(0.0, 0.7, 1.0), clamp(t, 0.0, 1.0));
    c = mix(c, vec3(0.1, 0.9, 0.2), clamp(t - 1.0, 0.0, 1.0));
    c = mix(c, vec3(1.0, 0.9, 0.0), clamp(t - 2.0, 0.0, 1.0));
    c = mix(c, vec3(1.0, 0.1, 0.0), clamp(t - 3.0, 0.0, 1.0));
    return vec4(c, 1.0);
}

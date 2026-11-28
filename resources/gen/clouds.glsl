#include "imes.imeslib/fbm.glsl"

uniform float coverage;
uniform float softness;
uniform float scale;
uniform float speed;
uniform vec4 color;
uniform vec4 shadecolor;
uniform float amount;

const float OCTAVES = 4.0;
const vec2 SHADE_OFFSET = vec2(0.0, 0.12);
const float SHADE_GAIN = 5.0;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution / u_resolution.y * scale + vec2(u_time * speed, 0.0);
    float n = fbm(p, OCTAVES);
    float nl = fbm(p + SHADE_OFFSET, OCTAVES);
    float th = 1.0 - coverage;
    float a = smoothstep(th - 0.5 * softness, th + 0.5 * softness, n);
    float lit = clamp(0.5 + (n - nl) * SHADE_GAIN, 0.0, 1.0);
    vec3 rgb = mix(shadecolor.rgb, color.rgb, lit);
    return vec4(mix(scene.rgb, rgb, a * color.a * amount), scene.a);
}

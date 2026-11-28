#include "imes.imeslib/color.glsl"

uniform float high;
uniform float low;
uniform float speed;
uniform float size;

const vec3 HIGH_COLOR = vec3(1.0, 0.15, 0.15);
const vec3 LOW_COLOR = vec3(0.2, 0.4, 1.0);

vec4 effect(vec4 scene, vec2 uv) {
    float l = luma(scene.rgb);
    vec2 p = uv * u_resolution;
    float stripe = step(0.5, fract((p.x + p.y) / (2.0 * max(size * u_px, 1.0)) + u_time * speed));
    vec3 rgb = scene.rgb;
    if (l >= high) rgb = mix(rgb, HIGH_COLOR, stripe);
    else if (l <= low) rgb = mix(rgb, LOW_COLOR, stripe);
    return vec4(rgb, scene.a);
}

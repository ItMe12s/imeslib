#include "imes.imeslib/hash.glsl"

uniform float amount;
uniform float size;
uniform float speed;
uniform float luma;
uniform float colored;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 cell = floor(uv * u_resolution / (max(size, 0.1) * u_px));
    float seed = mod(floor(u_time * speed), 997.0);
    vec3 p = vec3(cell, seed);
    vec3 n = hash33(p) + hash33(p + vec3(13.7, 91.1, 5.3)) - 1.0;
    n = mix(vec3(n.x), n, colored);
    float l = dot(scene.rgb, vec3(0.299, 0.587, 0.114));
    float w = mix(1.0, 1.0 - smoothstep(0.3, 1.0, l), luma);
    return vec4(scene.rgb + n * amount * w, scene.a);
}

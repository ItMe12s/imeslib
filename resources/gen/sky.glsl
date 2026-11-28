#include "imes.imeslib/fbm.glsl"

uniform vec4 topcolor;
uniform vec4 horizoncolor;
uniform vec4 color;
uniform vec4 shadecolor;
uniform float coverage;
uniform float scale;
uniform float speed;
uniform bool opaque;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float h = clamp((uv.y - u_anchor.y) / max(1.0 - u_anchor.y, 0.0001), 0.0, 1.0);
    vec3 rgb = mix(horizoncolor.rgb, topcolor.rgb, pow(h, 0.7));
    vec2 p = vec2(uv.x * u_resolution.x / u_resolution.y, (uv.y - u_anchor.y) * 2.2) * scale + vec2(u_time * speed, 0.0);
    float th = 1.0 - coverage;
    float body = smoothstep(th - 0.012, th + 0.012, fbm(p, 4.0));
    float below = smoothstep(th - 0.012, th + 0.012, fbm(p + vec2(0.0, -0.14), 4.0));
    rgb = mix(rgb, mix(shadecolor.rgb, color.rgb, below), body);
    float k = clamp(amount, 0.0, 1.0);
    return vec4(mix(scene.rgb, rgb, k), opaque ? mix(scene.a, 1.0, k) : scene.a);
}

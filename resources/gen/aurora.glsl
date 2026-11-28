#include "imes.imeslib/fbm.glsl"

uniform float height;
uniform float scale;
uniform float speed;
uniform vec4 color;
uniform vec4 topcolor;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float x = uv.x * u_resolution.x / u_resolution.y;
    float t = u_time * speed;
    float v0 = (uv.y - u_anchor.y) * u_resolution.y / u_px / max(height, 1.0);
    vec3 acc = vec3(0.0);
    for (int i = 0; i < 2; i++) {
        float o = float(i);
        float bd = (fbm(vec2(x * 0.8 * scale + o * 7.3, t * 0.1 + o * 2.1), 3.0) - 0.5) * 0.5;
        float v = v0 - bd - 0.08 * o;
        float rays = fbm(vec2(x * 7.0 * scale + o * 13.0, t * 0.3), 2.0);
        float prof = smoothstep(0.0, 0.08, v) * exp(-max(v, 0.0) * 2.2);
        float inten = prof * (0.35 + 1.1 * rays) * (1.0 - 0.35 * o);
        acc += mix(color.rgb, topcolor.rgb, clamp(v * 1.2, 0.0, 1.0)) * inten;
    }
    return vec4(scene.rgb + acc * color.a * amount, scene.a);
}

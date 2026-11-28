#include "imes.imeslib/color.glsl"

uniform float gain;
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float band = max(2.0 * u_texel.y, 0.01);
    float hits = 0.0;
    for (int i = 0; i < 32; i++) {
        float l = luma(texture2D(u_scene, vec2(uv.x, (float(i) + 0.5) / 32.0)).rgb);
        hits += 1.0 - smoothstep(0.0, band, abs(l - uv.y));
    }
    float v = clamp(hits / 32.0 * gain, 0.0, 1.0);
    vec3 rgb = mix(scene.rgb, vec3(0.03), amount) + color.rgb * v;
    return vec4(clamp(rgb, 0.0, 1.0), 1.0);
}

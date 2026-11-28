#include "imes.imeslib/color.glsl"

uniform float gain;
uniform vec4 color;
uniform float amount;

const int SAMPLES = 32;
const float BACKDROP = 0.03;

vec4 effect(vec4 scene, vec2 uv) {
    float band = max(2.0 * u_texel.y, 0.01);
    float hits = 0.0;
    for (int i = 0; i < SAMPLES; i++) {
        float l = luma(texture2D(u_scene, vec2(uv.x, (float(i) + 0.5) / float(SAMPLES))).rgb);
        hits += 1.0 - smoothstep(0.0, band, abs(l - uv.y));
    }
    float v = clamp(hits / float(SAMPLES) * gain, 0.0, 1.0);
    vec3 rgb = mix(scene.rgb, vec3(BACKDROP), amount) + color.rgb * v;
    return vec4(clamp(rgb, 0.0, 1.0), 1.0);
}

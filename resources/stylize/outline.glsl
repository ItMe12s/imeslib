#include "imes.imeslib/math.glsl"

uniform float width;
uniform vec4 color;
uniform float softness;

const float RING_STEP = TAU / 8.0;
const float RING_AVG = 0.125;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 o = u_sceneTexel * width * u_px;
    float l0 = dot(scene.rgb, LUMA);
    float maxA = 0.0;
    float sumA = 0.0;
    float maxL = 0.0;
    for (int i = 0; i < 8; i++) {
        float ang = float(i) * RING_STEP;
        vec4 s = texture2D(u_scene, uv + vec2(cos(ang), sin(ang)) * o);
        maxA = max(maxA, s.a);
        sumA += s.a;
        maxL = max(maxL, abs(dot(s.rgb, LUMA) - l0));
    }
    if (u_transparent) {
        float ring = mix(maxA, sumA * RING_AVG, softness);
        float outline = ring * (1.0 - scene.a) * color.a;
        float a = scene.a + outline;
        return vec4((scene.rgb * scene.a + color.rgb * outline) / max(a, 0.0001), a);
    }
    float e = smoothstep(0.05, 0.15 + 0.4 * softness, maxL);
    return vec4(mix(scene.rgb, color.rgb, e * color.a), scene.a);
}

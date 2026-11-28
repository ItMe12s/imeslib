uniform int mode;
uniform float exposure;
uniform float white;
uniform float amount;

const float HABLE_EXPOSURE_BIAS = 2.0;
// 1.0 / hableCurve(11.2)
const float HABLE_WHITE_SCALE = 1.3790642466;
const float AGX_MIN_EV = 12.47393;
const float AGX_RANGE_EV = 16.5;

vec3 hableCurve(vec3 x) {
    return (x * (0.15 * x + 0.05) + 0.004) / (x * (0.15 * x + 0.5) + 0.06) - 0.02 / 0.3;
}

vec3 agxCurve(vec3 c) {
    vec3 x = clamp((log2(max(c, vec3(0.000001))) + AGX_MIN_EV) / AGX_RANGE_EV, 0.0, 1.0);
    vec3 x2 = x * x;
    vec3 x4 = x2 * x2;
    return 15.5 * x4 * x2 - 40.14 * x4 * x + 31.96 * x4 - 6.868 * x2 * x + 0.4298 * x2 +
        0.1191 * x - 0.00232;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec3 c = max(scene.rgb, 0.0) * exp2(exposure);
    vec3 t;
    if (mode == 1) {
        float w = max(white, 1.0);
        t = c * (1.0 + c / (w * w)) / (1.0 + c);
    }
    else if (mode == 2) {
        t = agxCurve(c);
    }
    else if (mode == 3) {
        t = hableCurve(c * HABLE_EXPOSURE_BIAS) * HABLE_WHITE_SCALE;
    }
    else {
        t = (c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14);
    }
    return vec4(mix(scene.rgb, clamp(t, 0.0, 1.0), amount), scene.a);
}

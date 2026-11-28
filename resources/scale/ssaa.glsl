const int MAX_TAPS = 2;
const float TAP_BIAS = 0.01;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 taps = clamp(ceil(u_texel / u_sceneTexel * 0.5 - TAP_BIAS), 1.0, float(MAX_TAPS));
    if (taps.x * taps.y == 1.0) return scene;
    vec4 sum = vec4(0.0);
    for (int i = 0; i < MAX_TAPS; i++) {
        if (float(i) >= taps.x) break;
        for (int j = 0; j < MAX_TAPS; j++) {
            if (float(j) >= taps.y) break;
            vec2 offset = ((vec2(float(i), float(j)) + 0.5) / taps - 0.5) * u_texel;
            sum += texture2D(u_scene, uv + offset);
        }
    }
    return straightAlpha(sum / (taps.x * taps.y));
}

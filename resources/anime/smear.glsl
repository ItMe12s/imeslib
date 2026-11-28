uniform int mode;
uniform vec2 direction;
uniform float falloff;

const int TAPS = 10;
const float TAP_LAST = 9.0;

vec4 tap(vec2 uv, vec2 off) {
    return texture2D(u_scene, uv + off * u_sceneTexel);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 dir = direction * u_px;
    vec4 sum = vec4(0.0);
    float total = 0.0;
    if (mode == 0) {
        for (int i = 0; i < TAPS; i++) {
            float t = float(i) / TAP_LAST;
            float w = exp(-falloff * t);
            sum += tap(uv, -dir * t) * w;
            total += w;
        }
    }
    else {
        float w1 = exp(-falloff);
        float w2 = w1 * w1;
        sum = tap(uv, vec2(0.0)) + tap(uv, -dir) * w1 + tap(uv, dir) * w2;
        total = 1.0 + w1 + w2;
    }
    return straightAlpha(sum / total);
}

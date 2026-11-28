#include "imes.imeslib/ui_common.glsl"

uniform float power;
uniform float inset;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 hb = max(uiHalf(inset), vec2(1.0));
    vec2 q = max(abs(uiPos(uv)) / hb, vec2(0.0001));
    float n = max(power, 2.0);
    float k = pow(pow(q.x, n) + pow(q.y, n), 1.0 / n);
    vec2 g = pow(k, 1.0 - n) * pow(q, vec2(n - 1.0)) / hb;
    float d = (k - 1.0) / max(length(g), 0.0001);
    return vec4(scene.rgb, scene.a * fill(d, 1.0));
}

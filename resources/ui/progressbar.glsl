#include "imes.imeslib/ui_common.glsl"

uniform float progress;
uniform vec4 trackcolor;
uniform vec4 fillcolor;
uniform bool vertical;
uniform float inset;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uiPos(uv);
    vec2 hb = uiHalf(inset);
    vec2 q = vertical ? p.yx : p;
    vec2 hq = vertical ? hb.yx : hb;
    float r = hq.y;
    float track = fill(sdRoundBox(q, hq, r), 1.0);
    float fx = hq.x * clamp(progress, 0.0, 1.0);
    float bar = fill(sdRoundBox(q - vec2(fx - hq.x, 0.0), vec2(fx, hq.y), min(r, fx)), 1.0);
    bar *= step(0.0001, progress);
    vec4 base = overStraight(vec4(trackcolor.rgb, trackcolor.a * track), scene);
    return overStraight(vec4(fillcolor.rgb, fillcolor.a * bar), base);
}

#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sim_common.glsl"

uniform int count;
uniform float radius;
uniform float spread;
uniform float speed;
uniform float softness;
uniform vec4 color;
uniform vec4 rimcolor;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float t = u_time * speed;
    float f = 0.0;
    for (int i = 0; i < 8; i++) {
        if (i >= count) break;
        float id = float(i) * 7.31 + 1.0;
        vec2 c = spread *
            vec2(sin(t * (0.4 + 0.6 * hash11(id)) + TAU * hash11(id + 1.7)),
                 sin(t * (0.5 + 0.7 * hash11(id + 3.1)) + TAU * hash11(id + 5.3)));
        float r = radius * (0.6 + 0.4 * hash11(id + 9.7));
        vec2 d = p - c;
        f += r * r / (dot(d, d) + 1.0);
    }
    vec4 base = straightAlpha(texture2D(u_input, uv));
    float fill = smoothstep(1.0 - softness, 1.0 + softness, f);
    vec4 o = overStraight(vec4(color.rgb, fill * color.a), base);
    float rim = exp(-abs(f - 1.0) * 8.0) * rimcolor.a;
    return overStraight(vec4(rimcolor.rgb, rim), o);
}

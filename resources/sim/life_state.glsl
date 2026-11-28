#include "imes.imeslib/color.glsl"

uniform int rule;
uniform float rate;
uniform float seed;
uniform float reset;
uniform float trail;

float aliveAt(vec2 uv) {
    return step(0.75, texture2D(u_prev, uv).r);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 pv = texture2D(u_prev, uv);
    if (pv.a < 0.5 || reset > 0.5) {
        float on = step(seed, luma(scene.rgb) * scene.a);
        return vec4(on, on, 0.0, 1.0);
    }
    float cur = pv.r;
    float nr = cur;
    if (fract(u_time * rate) < u_delta * rate) {
        vec2 o = u_texel;
        float n = aliveAt(uv + vec2(-o.x, -o.y)) + aliveAt(uv + vec2(0.0, -o.y)) +
            aliveAt(uv + vec2(o.x, -o.y)) + aliveAt(uv + vec2(-o.x, 0.0)) +
            aliveAt(uv + vec2(o.x, 0.0)) + aliveAt(uv + vec2(-o.x, o.y)) +
            aliveAt(uv + vec2(0.0, o.y)) + aliveAt(uv + vec2(o.x, o.y));
        bool alive = cur > 0.75;
        if (rule == 0) {
            nr = (n > 2.5 && n < 3.5) || (alive && n > 1.5 && n < 2.5) ? 1.0 : 0.0;
        }
        else if (alive) nr = 0.5;
        else if (cur > 0.25) nr = 0.0;
        else nr = n > 1.5 && n < 2.5 ? 1.0 : 0.0;
    }
    float g = max(pv.g * pow(max(trail, 0.0001), u_delta * 60.0) - 1.0 / 255.0, 0.0);
    if (nr > 0.75) g = 1.0;
    else if (nr > 0.25) g = max(g, 0.5);
    return vec4(nr, g, 0.0, 1.0);
}

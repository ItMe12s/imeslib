#include "imes.imeslib/hash.glsl"

uniform vec2 blocks;
uniform float rate;
uniform float chance;
uniform float amount;
uniform float split;
uniform float corrupt;

vec4 effect(vec4 scene, vec2 uv) {
    float t = mod(floor(u_time * rate), 512.0);
    vec2 cell = floor(uv * blocks);
    float gate = step(1.0 - chance, hash12(cell + vec2(t * 1.3, t * 7.1)));
    vec2 off = (hash22(cell * 1.7 + vec2(t, 3.0 * t)) - 0.5) * 2.0 * amount * gate * vec2(1.0, 0.25);
    vec2 p = uv + off;
    float s = split * u_px * u_sceneTexel.x * mix(0.3, 1.0, gate);
    vec4 tr = texture2D(u_scene, p + vec2(s, 0.0));
    vec4 tg = texture2D(u_scene, p);
    vec4 tb = texture2D(u_scene, p - vec2(s, 0.0));
    vec4 c = straightAlpha(vec4(tr.r, tg.g, tb.b, tg.a));
    vec3 post = floor(c.gbr * 3.0 + 0.5) / 3.0;
    return vec4(mix(c.rgb, post, corrupt * gate), c.a);
}

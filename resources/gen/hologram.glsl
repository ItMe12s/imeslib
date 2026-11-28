#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/color.glsl"

uniform float linesize;
uniform float flicker;
uniform float glitch;
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float f = floor(u_time * 24.0);
    float py = uv.y * u_resolution.y / u_px;
    float band = hash12(vec2(floor(py / 40.0), f));
    float shift = band > 1.0 - 0.12 * glitch ? (hash12(vec2(f, 3.3)) - 0.5) * 0.06 * glitch : 0.0;
    vec4 s = shift != 0.0 ? straightAlpha(texture2D(u_scene, vec2(uv.x + shift, uv.y))) : scene;
    float scan = mix(1.0, 0.5 + 0.5 * sin(py / max(linesize, 0.5) * 6.28318530718), 0.5);
    float sweep = exp(-fract(uv.y - u_time * 0.12) * 18.0) * 0.35;
    vec3 holo = color.rgb * (0.25 + luma(s.rgb) * 1.3) * scan * (1.0 - flicker * hash11(f)) + sweep * color.rgb;
    return vec4(mix(scene.rgb, holo, color.a * amount), scene.a);
}

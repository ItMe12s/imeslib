#include "imes.imeslib/color.glsl"
#include "imes.imeslib/hash.glsl"

uniform float linesize;
uniform float flicker;
uniform float glitch;
uniform vec4 color;
uniform float amount;

const float FPS = 24.0;
const float BAND_HEIGHT = 40.0;
const float GLITCH_CHANCE = 0.12;
const float SHIFT_RANGE = 0.06;
const float SWEEP_SPEED = 0.12;
const float SWEEP_DECAY = 18.0;
const float SWEEP_GAIN = 0.35;

vec4 effect(vec4 scene, vec2 uv) {
    float f = floor(u_time * FPS);
    float py = uv.y * u_resolution.y / u_px;
    float band = hash12(vec2(floor(py / BAND_HEIGHT), f));
    float shift = band > 1.0 - GLITCH_CHANCE * glitch ?
        (hash12(vec2(f, 3.3)) - 0.5) * SHIFT_RANGE * glitch :
        0.0;
    vec4 s = shift != 0.0 ? straightAlpha(texture2D(u_scene, vec2(uv.x + shift, uv.y))) : scene;
    float scan = mix(1.0, 0.5 + 0.5 * sin(py / max(linesize, 0.5) * TAU), 0.5);
    float sweep = exp(-fract(uv.y - u_time * SWEEP_SPEED) * SWEEP_DECAY) * SWEEP_GAIN;
    vec3 holo = color.rgb * (0.25 + luma(s.rgb) * 1.3) * scan * (1.0 - flicker * hash11(f)) +
        sweep * color.rgb;
    return vec4(mix(scene.rgb, holo, color.a * amount), scene.a);
}

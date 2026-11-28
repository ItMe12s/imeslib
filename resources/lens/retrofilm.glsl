#include "imes.imeslib/color.glsl"
#include "imes.imeslib/hash.glsl"

uniform float fps;
uniform float weave;
uniform float grain;
uniform float dust;
uniform float scratches;
uniform float flicker;
uniform float fade;
uniform float warmth;
uniform float vignette;

const float SEED_WRAP = 997.0;
const float WEAVE_RATE = 0.4;
const float GRAIN_CELL = 1.5;
const float DUST_GRID = 40.0;
const float DUST_DENSITY = 0.012;
const float DUST_RADIUS = 0.22;
const float SCRATCH_ROWS = 24.0;
const float SCRATCH_WIDTH = 1.5;
const vec3 WARMTH_TINT = vec3(0.12, 0.02, -0.15);

float weaveNoise(float x) {
    float i = floor(x);
    return mix(hash11(i), hash11(i + 1.0), smoothstep(0.0, 1.0, x - i));
}

vec4 effect(vec4 scene, vec2 uv) {
    float f = mod(floor(u_time * max(fps, 1.0)), SEED_WRAP);
    vec2 aspect = vec2(u_resolution.x / u_resolution.y, 1.0);

    vec2 shake = vec2(weaveNoise(f * WEAVE_RATE), weaveNoise(f * WEAVE_RATE + 57.0)) - 0.5;
    vec4 c = straightAlpha(texture2D(u_scene, uv + shake * 2.0 * weave * u_px * u_sceneTexel));
    vec3 rgb = c.rgb;

    vec2 gp = floor(uv * u_resolution / GRAIN_CELL) + f * vec2(17.3, 31.1);
    rgb += (hash12(gp) + hash12(gp + 7.7) - 1.0) * grain;

    vec2 dp = uv * aspect * DUST_GRID;
    vec2 dc = floor(dp) + f * vec2(13.1, 7.9);
    float present = step(hash12(dc), dust * DUST_DENSITY);
    vec2 center = hash22(dc + 3.3) * 0.6 + 0.2;
    float speck = present * smoothstep(DUST_RADIUS, 0.0, length(fract(dp) - center));
    rgb += speck * (hash12(dc + 9.1) > 0.5 ? 0.5 : -0.5);

    float on = step(hash11(f * 13.7 + 5.0), scratches * 0.5);
    float sx = hash11(f * 7.1 + 3.0);
    float broken = step(0.3, hash12(vec2(floor(uv.y * SCRATCH_ROWS), f)));
    rgb += on * broken * smoothstep(SCRATCH_WIDTH / u_resolution.x, 0.0, abs(uv.x - sx)) * 0.4;

    rgb *= 1.0 + (hash11(f * 3.1 + 1.0) - 0.5) * flicker;

    rgb = mix(vec3(luma(rgb)), rgb, 1.0 - fade * 0.5);
    rgb = rgb * (1.0 - fade * 0.15) + fade * 0.08;
    rgb *= 1.0 + warmth * WARMTH_TINT;
    rgb *= 1.0 - vignette * smoothstep(0.5, 1.6, length((uv - u_anchor) * 2.0));

    return vec4(rgb, c.a);
}

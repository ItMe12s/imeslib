#include "imes.imeslib/hash.glsl"

uniform float jitter;
uniform float bleed;
uniform float tracking;
uniform float noise;
uniform float saturation;
uniform float headswitch;

const vec3 YIQ_Y = vec3(0.299, 0.587, 0.114);
const float FPS = 30.0;
const float BAND_COUNT = 48.0;

vec3 toYiq(vec3 c) {
    return vec3(dot(c, YIQ_Y), dot(c, vec3(0.596, -0.274, -0.322)), dot(c, vec3(0.211, -0.523, 0.312)));
}

vec4 effect(vec4 scene, vec2 uv) {
    float t = mod(floor(u_time * FPS), 512.0);
    float row = floor(uv.y * u_resolution.y * 0.5);
    float band = floor(uv.y * BAND_COUNT);
    float rowHash = hash12(vec2(row, t));
    float bandHash = hash12(vec2(band, t));
    float bandGate = step(0.92, hash12(vec2(band + 7.0, t)));

    float shift = jitter * ((rowHash - 0.5) * 0.002 + (bandHash - 0.5) * bandGate * 0.04);

    float r = fract(uv.y - (1.0 - fract(u_time * 0.12)));
    float bar = (1.0 - smoothstep(0.0, 0.12, r)) * smoothstep(0.0, 0.01, r);
    shift += tracking * bar * (0.03 * (rowHash - 0.5) + 0.01 * sin(uv.y * 400.0 + u_time * 20.0));

    float hs = smoothstep(0.08, 0.0, uv.y);
    shift += headswitch * (hs * hs * 0.06 + hs * (rowHash - 0.5) * 0.03);

    vec2 tx = vec2(u_sceneTexel.x * bleed * u_px, 0.0);
    vec2 p = vec2(uv.x + shift, uv.y);
    vec4 c0 = texture2D(u_scene, p);
    vec4 c1 = texture2D(u_scene, p - tx);
    vec4 c2 = texture2D(u_scene, p - tx * 2.0);
    vec4 c3 = texture2D(u_scene, p - tx * 3.0);
    vec4 c4 = texture2D(u_scene, p + tx);

    vec4 centre = straightAlpha(c0);
    vec4 smear = straightAlpha(c0 * 0.3 + c1 * 0.3 + c2 * 0.2 + c3 * 0.1 + c4 * 0.1);

    float y = toYiq(centre.rgb).x;
    vec2 iq = toYiq(smear.rgb).yz * saturation;

    float grain = hash12(floor(uv * u_resolution * 0.5) + vec2(t * 17.0, t * 31.0));
    y += (grain - 0.5) * noise * 0.2;
    y += bar * tracking * (grain - 0.3) * 0.5;
    y += (rowHash - 0.5) * noise * 0.04;

    vec3 col = vec3(
        y + 0.956 * iq.x + 0.621 * iq.y,
        y - 0.272 * iq.x - 0.647 * iq.y,
        y - 1.106 * iq.x + 1.703 * iq.y
    );
    return vec4(clamp(col, 0.0, 1.0), centre.a);
}

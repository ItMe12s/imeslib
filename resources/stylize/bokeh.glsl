#include "imes.imeslib/color.glsl"
#include "imes.imeslib/dither.glsl"

uniform float radius;
uniform float focus;
uniform float falloff;
uniform float highlight;

const int TAPS = 32;
const float MIN_RADIUS = 0.05;
const float HIGHLIGHT_POWER = 4.0;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 aspect = vec2(u_resolution.x / u_resolution.y, 1.0);
    float reach = smoothstep(focus, focus + max(falloff, 0.0001), length((uv - u_anchor) * aspect));
    float r = radius * u_px * (focus > 0.0001 ? reach : 1.0);
    if (r < MIN_RADIUS) return scene;
    float turn = ign(uv * u_resolution) * TAU;
    mat2 spin = mat2(cos(turn), sin(turn), -sin(turn), cos(turn));
    vec2 span = r * u_sceneTexel;
    vec4 sum = vec4(0.0);
    float total = 0.0;
    for (int i = 0; i < TAPS; i++) {
        float theta = float(i) * GOLDEN_ANGLE;
        vec2 p = vec2(cos(theta), sin(theta)) * sqrt((float(i) + 0.5) / float(TAPS));
        vec4 tap = texture2D(u_scene, uv + spin * p * span);
        float weight = 1.0 + pow(luma(tap.rgb), HIGHLIGHT_POWER) * highlight;
        sum += tap * weight;
        total += weight;
    }
    return straightAlpha(sum / total);
}

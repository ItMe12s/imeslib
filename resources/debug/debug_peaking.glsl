#include "imes.imeslib/color.glsl"

uniform float threshold;
uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 t = u_sceneTexel;
    float c = luma(texture2D(u_scene, uv).rgb);
    float lap =
        abs(4.0 * c - luma(texture2D(u_scene, uv + vec2(t.x, 0.0)).rgb) -
            luma(texture2D(u_scene, uv - vec2(t.x, 0.0)).rgb) -
            luma(texture2D(u_scene, uv + vec2(0.0, t.y)).rgb) -
            luma(texture2D(u_scene, uv - vec2(0.0, t.y)).rgb));
    float peak = smoothstep(threshold, threshold * 2.0 + 0.0001, lap);
    return vec4(mix(scene.rgb, color.rgb, peak * color.a), scene.a);
}

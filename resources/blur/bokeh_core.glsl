#include "imes.imeslib/dither.glsl"

#ifndef BOKEH_TAPS
    #define BOKEH_TAPS 16
#endif

uniform float radius;
uniform float focus;
uniform float falloff;
uniform float highlight;

vec4 bokehBlur(vec4 scene, vec2 uv) {
    vec2 aspect = vec2(u_resolution.x / u_resolution.y, 1.0);
    float reach = smoothstep(focus, focus + max(falloff, 0.0001), length((uv - u_anchor) * aspect));
    float r = radius * u_px * (focus > 0.0001 ? reach : 1.0);
    if (r < 0.05) return scene;
    float turn = ign(uv * u_resolution) * 6.2831853;
    float c = cos(turn);
    float s = sin(turn);
    vec4 sum = vec4(0.0);
    float total = 0.0;
    for (int i = 0; i < BOKEH_TAPS; i++) {
        float d = sqrt((float(i) + 0.5) / float(BOKEH_TAPS));
        float theta = float(i) * 2.39996323;
        vec2 p = vec2(cos(theta), sin(theta)) * d;
        vec2 q = vec2(c * p.x - s * p.y, s * p.x + c * p.y);
        vec4 tap = texture2D(u_scene, uv + q * r * u_sceneTexel);
        float luma = max(dot(tap.rgb, vec3(0.299, 0.587, 0.114)), 0.0);
        float weight = 1.0 + pow(luma, 4.0) * highlight;
        sum += tap * weight;
        total += weight;
    }
    return straightAlpha(sum / total);
}

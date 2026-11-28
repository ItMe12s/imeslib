#include "imes.imeslib/sdf.glsl"

uniform vec4 rect;
uniform float feather;
uniform vec4 fillcolor;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 center = (rect.xy + 0.5 * rect.zw - uv) * u_resolution;
    float d = sdBox(-center, 0.5 * rect.zw * u_resolution);
    float w = max(feather * u_px, 1.0);
    float m = 1.0 - smoothstep(-w, w, d);
    vec4 pm =
        mix(vec4(fillcolor.rgb * fillcolor.a, fillcolor.a), vec4(scene.rgb * scene.a, scene.a), m);
    return vec4(pm.rgb / max(pm.a, 0.0001), pm.a);
}

#include "imes.imeslib/ui_common.glsl"

uniform float radius;
uniform float inset;
uniform vec2 offset;
uniform float blur;
uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    float d = uiBoxDist(uv - offset * u_px / u_resolution, inset, radius);
    float shadow = fill(d, max(blur * u_px, 1.0)) * color.a;
    return overStraight(scene, vec4(color.rgb, shadow));
}

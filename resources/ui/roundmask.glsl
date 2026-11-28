#include "imes.imeslib/ui_common.glsl"

uniform float radius;
uniform float inset;

vec4 effect(vec4 scene, vec2 uv) {
    return vec4(scene.rgb, scene.a * fill(uiBoxDist(uv, inset, radius), 1.0));
}

#include "imes.imeslib/color.glsl"

uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    return overStraight(color, scene);
}

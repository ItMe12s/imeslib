#include "imes.imeslib/transition_common.glsl"

uniform sampler2D to;
uniform vec4 to_rect;
uniform float progress;
uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    if (progress <= 0.0) return scene;
    vec4 dest = transitionTarget(to, to_rect, uv, color);
    return mix(scene, dest, min(progress, 1.0));
}

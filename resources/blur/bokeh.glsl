#define BOKEH_TAPS 32
#include "imes.imeslib/bokeh_core.glsl"

vec4 effect(vec4 scene, vec2 uv) {
    return bokehBlur(scene, uv);
}

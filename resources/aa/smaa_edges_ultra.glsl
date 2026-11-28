#define SMAA_THRESHOLD 0.05
#include "imes.imeslib/smaa_edges_core.glsl"

vec4 effect(vec4 scene, vec2 uv) {
    return smaaEdges(uv);
}

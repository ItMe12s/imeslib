#include "imes.imeslib/color.glsl"

uniform sampler2D lut;
uniform vec4 lut_rect;
uniform float size;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec3 graded = lut3dRect(lut, lut_rect, scene.rgb, size);
    return vec4(mix(scene.rgb, graded, amount), scene.a);
}

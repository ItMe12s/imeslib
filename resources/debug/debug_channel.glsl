#include "imes.imeslib/color.glsl"

uniform int channel;
uniform bool gray;

vec4 effect(vec4 scene, vec2 uv) {
    float v = scene.r;
    vec3 tintc = vec3(1.0, 0.0, 0.0);
    if (channel == 1) {
        v = scene.g;
        tintc = vec3(0.0, 1.0, 0.0);
    }
    else if (channel == 2) {
        v = scene.b;
        tintc = vec3(0.0, 0.0, 1.0);
    }
    else if (channel == 3) {
        v = scene.a;
        tintc = vec3(1.0);
    }
    else if (channel == 4) {
        v = luma(scene.rgb);
        tintc = vec3(1.0);
    }
    return vec4(gray ? vec3(v) : v * tintc, 1.0);
}

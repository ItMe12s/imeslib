#include "imes.imeslib/color.glsl"

uniform float hold;
uniform float zoom;

vec4 effect(vec4 scene, vec2 uv) {
    if (hold <= 0.0) return scene;
    float z = pow(max(zoom, 0.0001), u_delta);
    vec2 q = clamp(u_anchor + (uv - u_anchor) / z, 0.0, 1.0);
    vec4 pv = prevAt(q);
    vec4 sp = premul(scene);
    vec4 pp = premul(pv);
    vec4 o = mix(sp, pp, min(hold, 1.0));
    return unpremul(o);
}

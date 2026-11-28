#include "imes.imeslib/sim_common.glsl"

uniform float refraction;
uniform float specular;
uniform vec4 color;

float hAt(vec2 uv) {
    return simSigned(simField(u_scene, uv, u_sceneTexel, false));
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 t = u_sceneTexel;
    float h0 = hAt(uv);
    vec2 g = vec2(hAt(uv + vec2(t.x, 0.0)) - h0, hAt(uv + vec2(0.0, t.y)) - h0);
    vec4 src = straightAlpha(texture2D(u_input, uv + g * refraction * 0.1));
    vec3 n = normalize(vec3(-g * 6.0, 1.0));
    vec3 hv = normalize(normalize(vec3(-0.5, 0.6, 0.8)) + vec3(0.0, 0.0, 1.0));
    float spec = pow(max(dot(n, hv), 0.0), 80.0) * specular * color.a;
    return vec4(src.rgb + color.rgb * spec, src.a);
}

#include "imes.imeslib/fbm.glsl"
#include "imes.imeslib/sdf.glsl"

uniform float radius;
uniform float arms;
uniform float twist;
uniform float speed;
uniform vec4 color;
uniform vec4 corecolor;
uniform float amount;

const float ARM_SHARPNESS = 2.5;
const float FALLOFF = 2.6;
const float BULGE_FALLOFF = 45.0;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 q = (uv - u_anchor) * u_resolution / u_px / max(radius, 1.0);
    float r = length(q);
    float spin = u_time * speed * TAU;
    float phase = max(floor(arms), 1.0) * (angleOf(q) + twist * log(r + 0.1)) - spin;
    float arm = pow(0.5 + 0.5 * cos(phase), ARM_SHARPNESS);
    float n = fbm(rot2(-spin / (r + 0.3)) * q * 5.0, 3.0);
    float fall = exp(-r * FALLOFF) * (1.0 - smoothstep(0.85, 1.0, r));
    float bulge = exp(-r * r * BULGE_FALLOFF);
    vec3 rgb = color.rgb * arm * (0.5 + 0.9 * n) * fall * 1.6 + corecolor.rgb * bulge * 1.2;
    return vec4(scene.rgb + rgb * color.a * amount, scene.a);
}

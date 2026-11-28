#include "imes.imeslib/fbm.glsl"

uniform vec2 target;
uniform float width;
uniform float halo;
uniform float taper;
uniform float speed;
uniform vec4 color;
uniform vec4 corecolor;
uniform float amount;

const float TAPER_FLOOR = 0.35;
const float CORE_SHARPNESS = 1.2;
const float HALO_REACH = 0.3;
const float HALO_GAIN = 0.7;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution / u_px;
    vec2 a = u_anchor * u_resolution / u_px;
    vec2 ab = target * u_resolution / u_px - a;
    float len = max(length(ab), 1.0);
    vec2 e = ab / len;
    vec2 rp = p - a;
    float s = dot(rp, e);
    float ad = abs(dot(rp, vec2(-e.y, e.x)));
    float ramp = max(taper, 1.0);
    float tp = smoothstep(0.0, ramp, s) * smoothstep(0.0, ramp, len - s);
    float w = max(width * 0.5 * mix(TAPER_FLOOR, 1.0, tp), 0.5);
    float n = fbm(vec2(s / 90.0 - u_time * speed * 2.0, ad / 40.0), 3.0);
    float core = exp(-CORE_SHARPNESS * ad * ad / (w * w));
    float h = exp(-ad / max(halo * HALO_REACH, 1.0)) * (0.6 + 0.8 * n) * HALO_GAIN;
    vec3 rgb = (corecolor.rgb * core + color.rgb * h) * tp;
    return vec4(scene.rgb + rgb * color.a * amount, scene.a);
}

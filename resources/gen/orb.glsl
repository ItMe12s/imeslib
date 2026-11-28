#include "imes.imeslib/sdf.glsl"

uniform float radius;
uniform float glowsize;
uniform float rays;
uniform float raylength;
uniform float speed;
uniform vec4 color;
uniform vec4 corecolor;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float aa = 1.0 / u_px;
    float r = length(p);
    float disc = 1.0 - smoothstep(radius - aa, radius + aa, r);
    float x = max(r - radius, 0.0);
    float glow = exp(-x / max(glowsize * 0.35, 1.0)) * (1.0 - disc);
    float n = max(floor(rays), 0.0);
    float a = angleOf(p);
    float spin = u_time * speed * 6.28318530718;
    float ray = pow(0.5 + 0.5 * cos(a * n + spin), 3.0);
    ray = max(ray, 0.6 * pow(0.5 + 0.5 * cos(a * (n + 3.0) - spin * 1.3), 3.0));
    float corona = n > 0.5 ? ray * exp(-x / max(raylength * 0.35, 1.0)) * (1.0 - disc) * 0.8 : 0.0;
    vec3 rgb = corecolor.rgb * disc + color.rgb * (glow * 0.9 + corona);
    return vec4(scene.rgb + rgb * color.a * amount, scene.a);
}

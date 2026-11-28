#include "imes.imeslib/sdf.glsl"

uniform float radius;
uniform float glowsize;
uniform float rays;
uniform float raylength;
uniform float speed;
uniform vec4 color;
uniform vec4 corecolor;
uniform float amount;

const float REACH = 0.35;
const float RAY_POWER = 3.0;
const float EXTRA_RAYS = 3.0;
const float COUNTER_SPIN = 1.3;
const float COUNTER_GAIN = 0.6;
const float CORONA_GAIN = 0.8;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution / u_px;
    float aa = 1.0 / u_px;
    float r = length(p);
    float disc = 1.0 - smoothstep(radius - aa, radius + aa, r);
    float x = max(r - radius, 0.0);
    float glow = exp(-x / max(glowsize * REACH, 1.0)) * (1.0 - disc);
    float n = max(floor(rays), 0.0);
    float a = angleOf(p);
    float spin = u_time * speed * TAU;
    float ray = pow(0.5 + 0.5 * cos(a * n + spin), RAY_POWER);
    ray =
        max(ray,
            COUNTER_GAIN *
                pow(0.5 + 0.5 * cos(a * (n + EXTRA_RAYS) - spin * COUNTER_SPIN), RAY_POWER));
    float corona =
        n > 0.5 ? ray * exp(-x / max(raylength * REACH, 1.0)) * (1.0 - disc) * CORONA_GAIN : 0.0;
    vec3 rgb = corecolor.rgb * disc + color.rgb * (glow * 0.9 + corona);
    return vec4(scene.rgb + rgb * color.a * amount, scene.a);
}

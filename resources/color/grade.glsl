#include "imes.imeslib/color.glsl"

uniform float exposure;
uniform float contrast;
uniform float brightness;
uniform float saturation;
uniform float vibrance;
uniform float temperature;
uniform float tint;
uniform float hue;
uniform vec4 lift;
uniform vec4 gamma;
uniform vec4 gain;

const float TEMPERATURE_SHIFT = 0.25;

vec4 effect(vec4 scene, vec2 uv) {
    vec3 c = scene.rgb * exp2(exposure);
    c *= vec3(
        1.0 + TEMPERATURE_SHIFT * temperature,
        1.0 - TEMPERATURE_SHIFT * tint,
        1.0 - TEMPERATURE_SHIFT * temperature
    );

    vec3 l = lift.rgb + lift.w;
    vec3 g = max(gamma.rgb * gamma.w, vec3(0.0001));
    vec3 k = gain.rgb * gain.w;
    c = max(k * (c + l * (1.0 - c)), 0.0);
    c = vec3(
        g.r == 1.0 ? c.r : pow(c.r, 1.0 / g.r),
        g.g == 1.0 ? c.g : pow(c.g, 1.0 / g.g),
        g.b == 1.0 ? c.b : pow(c.b, 1.0 / g.b)
    );

    c = mix(vec3(0.5), c, contrast);
    c += brightness;

    c = mix(vec3(luma(c)), c, saturation);

    float sat = max(max(c.r, c.g), c.b) - min(min(c.r, c.g), c.b);
    c = mix(vec3(luma(c)), c, 1.0 + vibrance * (1.0 - clamp(sat, 0.0, 1.0)));

    if (hue != 0.0) c = hueRotate(c, radians(hue));
    return vec4(c, scene.a);
}

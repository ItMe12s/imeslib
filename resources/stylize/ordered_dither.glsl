#include "imes.imeslib/dither.glsl"

uniform sampler2D noise;
uniform vec4 noise_rect;
uniform int mode;
uniform float levels;
uniform float scale;
uniform int count;
uniform float spread;
uniform vec4 palette[8];
uniform float amount;

float threshold(vec2 p) {
    if (mode == 0) return bayer2(p);
    if (mode == 1) return bayer4(p);
    if (mode == 2) return bayer8(p);
    if (mode == 3) {
        vec2 t = (mod(floor(p), 64.0) + 0.5) / 64.0;
        return texture2D(noise, noise_rect.xy + t * noise_rect.zw).r;
    }
    return ign(floor(p));
}

vec3 nearest(vec3 c) {
    vec3 best = palette[0].rgb;
    float bestD = 1000.0;
    for (int i = 0; i < 8; i++) {
        if (i >= count) break;
        vec3 d = c - palette[i].rgb;
        float dist = dot(d, d);
        if (dist < bestD) {
            bestD = dist;
            best = palette[i].rgb;
        }
    }
    return best;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution / max(scale, 1.0) * u_px;
    float t = threshold(p);
    vec3 result;
    if (count > 0) {
        result = nearest(clamp(scene.rgb + (t - 0.5) * spread, 0.0, 1.0));
    }
    else {
        float steps = max(levels, 2.0) - 1.0;
        result = clamp(floor(scene.rgb * steps + t) / steps, 0.0, 1.0);
    }
    return vec4(mix(scene.rgb, result, amount), scene.a);
}

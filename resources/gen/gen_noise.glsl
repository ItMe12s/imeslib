#include "imes.imeslib/fbm.glsl"
#include "imes.imeslib/noise.glsl"
#include "imes.imeslib/pattern.glsl"

uniform int mode;
uniform float scale;
uniform float octaves;
uniform vec2 speed;
uniform float contrast;
uniform vec4 lowcolor;
uniform vec4 highcolor;
uniform float amount;

float simplexFbm(vec2 p, float oct) {
    float sum = 0.0;
    float norm = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 4; i++) {
        float w = clamp(oct - float(i), 0.0, 1.0);
        if (w <= 0.0) break;
        sum += amp * w * snoise(p);
        norm += amp * w;
        p = p * 2.03 + vec2(17.1, 31.7);
        amp *= 0.5;
    }
    return sum / max(norm, 0.0001) * 0.5 + 0.5;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution / u_resolution.y * scale + speed * u_time;
    float oct = clamp(octaves, 1.0, 4.0);
    float n;
    if (mode == 0) n = fbm(p, oct);
    else if (mode == 1) n = simplexFbm(p, oct);
    else if (mode == 2) n = clamp(cellular(p).x, 0.0, 1.0);
    else if (mode == 3) n = 1.0 - smoothstep(0.0, 0.2, voronoiEdge(p).y);
    else n = fbm(domainWarp(p, 0.6, min(oct, 3.0)), oct);
    n = clamp((n - 0.5) * contrast + 0.5, 0.0, 1.0);
    vec4 c = mix(lowcolor, highcolor, n);
    return vec4(mix(scene.rgb, c.rgb, c.a * clamp(amount, 0.0, 1.0)), scene.a);
}

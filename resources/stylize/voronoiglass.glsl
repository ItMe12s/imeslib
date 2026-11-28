#include "imes.imeslib/hash.glsl"

uniform float scale;
uniform float refraction;
uniform float edges;
uniform vec4 edgecolor;
uniform float tint;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * vec2(u_resolution.x / u_resolution.y, 1.0) * scale;
    vec2 ip = floor(p);
    vec2 fp = fract(p);
    float f1 = 8.0;
    float f2 = 8.0;
    vec2 best = vec2(0.0);
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            vec2 g = vec2(float(i), float(j));
            float d = length(g + hash22(ip + g) - fp);
            if (d < f1) {
                f2 = f1;
                f1 = d;
                best = ip + g;
            }
            else if (d < f2) {
                f2 = d;
            }
        }
    }
    vec2 off = (hash22(best + vec2(3.7, 9.1)) - 0.5) * 2.0 * refraction * u_px * u_sceneTexel;
    vec3 c = sceneAt(uv + off).rgb;
    c *= 1.0 + (hash33(vec3(best, 6.3)) - 0.5) * 2.0 * tint;
    float e = 1.0 - smoothstep(0.0, 0.08, f2 - f1);
    c = mix(c, edgecolor.rgb, e * edges * edgecolor.a);
    return vec4(c, scene.a);
}

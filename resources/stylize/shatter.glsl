#include "imes.imeslib/hash.glsl"

uniform float cells;
uniform float width;
uniform vec4 crackcolor;
uniform float spread;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = (uv - u_anchor) * asp;
    float k = cells * inversesqrt(length(p) + 0.05);
    vec2 q = p * k;
    vec2 ip = floor(q);
    vec2 fp = fract(q);
    float f1 = 8.0;
    float f2 = 8.0;
    vec2 best = vec2(0.0);
    vec2 bestPoint = vec2(0.0);
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            vec2 g = vec2(float(i), float(j));
            vec2 pt = g + hash22(ip + g);
            float d = length(pt - fp);
            if (d < f1) {
                f2 = f1;
                f1 = d;
                best = ip + g;
                bestPoint = ip + pt;
            }
            else if (d < f2) {
                f2 = d;
            }
        }
    }
    vec3 h = hash33(vec3(best, 3.1));
    vec2 dir = bestPoint / max(length(bestPoint), 0.0001);
    vec2 disp = dir * (0.4 + 0.6 * h.x) * spread * 0.25;
    float ang = (h.y - 0.5) * spread * 0.6;
    vec2 d = (q - bestPoint) / (k * 0.75);
    float ca = cos(ang);
    float sa = sin(ang);
    vec2 rd = vec2(ca * d.x + sa * d.y, -sa * d.x + ca * d.y);
    vec2 src = p - disp - d + rd;
    vec4 c = sceneAt(u_anchor + src / asp);

    float edgePx = (f2 - f1) * 0.5 / (k * 0.75) * u_resolution.y;
    float hw = 0.5 * width * u_px + spread * u_resolution.y * 0.004;
    float line = 1.0 - smoothstep(hw - 0.75, hw + 0.75, edgePx);
    c.rgb = mix(c.rgb, crackcolor.rgb, line * crackcolor.a);
    return c;
}

#include "imes.imeslib/fbm.glsl"

uniform float width;
uniform vec4 color1;
uniform vec4 color2;
uniform float speed;
uniform float scale;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 lo = min(u_uvRect.xy, u_uvRect.xy + u_uvRect.zw);
    vec2 hi = max(u_uvRect.xy, u_uvRect.xy + u_uvRect.zw);
    vec2 pt = u_uvRect.zw / u_quad.zw;
    float cover = 0.0;
    for (int i = 0; i < 12; i++) {
        float angle = float(i) * 0.5235988;
        float r = width * mix(1.0, 0.55, mod(float(i), 2.0));
        vec2 tap = uv + vec2(cos(angle), sin(angle)) * r * pt;
        if (tap == clamp(tap, lo, hi)) cover += texture2D(CC_Texture0, tap).a;
    }
    cover /= 12.0;
    vec2 p = (local - u_quad.xy) * scale * 0.1;
    vec2 flow = vec2(0.0, -u_time * speed);
    float n = 0.65 * valueNoise(p + flow) + 0.35 * valueNoise(p * 2.1 - flow * 1.3);
    vec4 col = mix(color2, color1, n);
    float e = clamp(cover * 1.8, 0.0, 1.0) * (0.3 + 1.1 * n) * (1.0 - src.a) * col.a;
    return src + vec4(col.rgb, 1.0) * clamp(e, 0.0, 1.0);
}

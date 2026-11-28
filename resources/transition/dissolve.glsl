#include "imes.imeslib/fbm.glsl"

uniform sampler2D to;
uniform vec4 to_rect;
uniform float progress;
uniform float scale;
uniform float edge;
uniform vec4 edgecolor;
uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    if (progress <= 0.0) return scene;
    vec4 t = texture2D(to, to_rect.xy + uv * to_rect.zw);
    float a = t.a + color.a * (1.0 - t.a);
    vec4 dest = vec4((t.rgb * t.a + color.rgb * color.a * (1.0 - t.a)) / max(a, 0.0001), a);
    if (progress >= 1.0) return dest;

    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    float v = fbm(uv * asp * scale, 4.0);
    float pe = progress * (1.0 + edge);
    vec4 outc = v < pe - edge ? dest : scene;
    if (edge > 0.0 && v >= pe - edge && v < pe) {
        float glow = (1.0 - (v - (pe - edge)) / edge) * edgecolor.a;
        outc = vec4(mix(outc.rgb, edgecolor.rgb, glow), max(outc.a, glow));
    }
    return outc;
}

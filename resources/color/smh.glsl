#include "imes.imeslib/color.glsl"

uniform vec4 shadows;
uniform vec4 midtones;
uniform vec4 highlights;
uniform float shadowEnd;
uniform float highlightStart;

vec4 effect(vec4 scene, vec2 uv) {
    float l = luma(scene.rgb);
    float ws = 1.0 - smoothstep(0.0, max(shadowEnd, 0.001), l);
    float wh = smoothstep(min(highlightStart, 0.999), 1.0, l);
    float wm = max(1.0 - ws - wh, 0.0);
    vec3 c = scene.rgb;
    c += (shadows.rgb + shadows.w) * ws;
    c += (midtones.rgb + midtones.w) * wm;
    c += (highlights.rgb + highlights.w) * wh;
    return vec4(c, scene.a);
}

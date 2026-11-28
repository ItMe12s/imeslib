#include "imes.imeslib/color.glsl"

uniform sampler2D source;
uniform vec4 source_rect;
uniform bool usescene;
uniform int channel;
uniform bool invert;
uniform float feather;
uniform float low;
uniform float high;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 c = usescene ? scene : texture2D(source, source_rect.xy + uv * source_rect.zw);
    float v = c.r;
    if (channel == 1) v = c.g;
    else if (channel == 2) v = c.b;
    else if (channel == 3) v = c.a;
    else if (channel == 4) v = luma(c.rgb);
    float hi = max(high, low + 0.0001);
    float m = smoothstep(low - feather, hi + feather, v);
    if (invert) m = 1.0 - m;
    return vec4(scene.rgb, scene.a * m);
}

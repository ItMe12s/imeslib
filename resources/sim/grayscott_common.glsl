#include "imes.imeslib/bits.glsl"

uniform float feed;
uniform float kill;
uniform int preset;

float gsDecode(vec2 c) {
    return (c.x * 65280.0 + c.y * 255.0) / 65535.0;
}

vec4 gsStep(sampler2D s, vec2 uv, vec2 o) {
    vec4 c = texture2D(s, uv);
    vec4 l = (texture2D(s, uv + vec2(o.x, 0.0)) + texture2D(s, uv - vec2(o.x, 0.0)) +
              texture2D(s, uv + vec2(0.0, o.y)) + texture2D(s, uv - vec2(0.0, o.y))) *
        0.2;
    l += (texture2D(s, uv + o) + texture2D(s, uv - o) + texture2D(s, uv + vec2(o.x, -o.y)) +
          texture2D(s, uv + vec2(-o.x, o.y))) *
        0.05;
    l -= c;
    float f = feed;
    float k = kill;
    if (preset == 1) {
        f = 0.03;
        k = 0.062;
    }
    else if (preset == 2) {
        f = 0.078;
        k = 0.061;
    }
    else if (preset == 3) {
        f = 0.0367;
        k = 0.0649;
    }
    else if (preset == 4) {
        f = 0.0545;
        k = 0.062;
    }
    float a = gsDecode(c.rg);
    float b = gsDecode(c.ba);
    float r = a * b * b;
    float na = a + gsDecode(l.rg) - r + f * (1.0 - a);
    float nb = b + 0.5 * gsDecode(l.ba) + r - (k + f) * b;
    return vec4(pack16(clamp(na, 0.0, 1.0)), pack16(clamp(nb, 0.0, 1.0)));
}

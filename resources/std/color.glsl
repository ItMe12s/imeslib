#include "imes.imeslib/math.glsl"

float luma(vec3 c) {
    return dot(c, LUMA);
}

vec3 rgb2hsv(vec3 c) {
    float mx = max(max(c.r, c.g), c.b);
    float mn = min(min(c.r, c.g), c.b);
    float d = mx - mn;
    float h = 0.0;
    if (d > 0.0) {
        if (mx == c.r) {
            h = mod((c.g - c.b) / d, 6.0);
        }
        else if (mx == c.g) {
            h = (c.b - c.r) / d + 2.0;
        }
        else {
            h = (c.r - c.g) / d + 4.0;
        }
        h /= 6.0;
    }
    float s = mx > 0.0 ? d / mx : 0.0;
    return vec3(h, s, mx);
}

vec3 hsv2rgb(vec3 c) {
    vec3 k = abs(fract(c.x + vec3(0.0, 2.0 / 3.0, 1.0 / 3.0)) * 6.0 - 3.0);
    return c.z * mix(vec3(1.0), clamp(k - 1.0, 0.0, 1.0), c.y);
}

vec3 palette(float t, vec3 a, vec3 b, vec3 c, vec3 d) {
    return a + b * cos(TAU * (c * t + d));
}

vec3 lut3dRect(sampler2D lut, vec4 rect, vec3 c, float size) {
    c = clamp(c, 0.0, 1.0) * (size - 1.0);
    float slice = floor(c.b);
    float next = min(slice + 1.0, size - 1.0);
    vec2 inv = vec2(1.0 / (size * size), 1.0 / size);
    float v = 1.0 - (c.g + 0.5) * inv.y;
    vec3 a = texture2D(lut, rect.xy + vec2((slice * size + c.r + 0.5) * inv.x, v) * rect.zw).rgb;
    vec3 b = texture2D(lut, rect.xy + vec2((next * size + c.r + 0.5) * inv.x, v) * rect.zw).rgb;
    return mix(a, b, c.b - slice);
}

float softKnee(vec3 c, float threshold, float knee) {
    float l = max(max(c.r, c.g), c.b);
    float s = clamp(l - threshold + knee, 0.0, 2.0 * knee);
    s = s * s / (4.0 * knee + 0.0001);
    return max(s, l - threshold) / max(l, 0.0001);
}

vec3 hueRotate(vec3 c, float angle) {
    float s = sin(angle);
    float k = cos(angle);
    vec3 axis = vec3(1.0 / SQRT3);
    return c * k + cross(axis, c) * s + axis * dot(axis, c) * (1.0 - k);
}

vec4 premul(vec4 c) {
    return vec4(c.rgb * c.a, c.a);
}

vec4 unpremul(vec4 c) {
    return vec4(min(c.rgb, c.a) / max(c.a, 0.0001), c.a);
}

vec4 overStraight(vec4 src, vec4 dst) {
    float a = src.a + dst.a * (1.0 - src.a);
    return vec4((src.rgb * src.a + dst.rgb * dst.a * (1.0 - src.a)) / max(a, 0.0001), a);
}

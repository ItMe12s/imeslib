float luma(vec3 c) {
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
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
    return a + b * cos(6.28318530718 * (c * t + d));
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
    vec3 axis = vec3(0.57735026919);
    return c * k + cross(axis, c) * s + axis * dot(axis, c) * (1.0 - k);
}

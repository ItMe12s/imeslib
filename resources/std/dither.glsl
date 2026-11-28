float ign(vec2 p) {
    return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
}

float bayerLevel(vec2 p) {
    vec2 q = mod(floor(p), 2.0);
    return 2.0 * q.x + 3.0 * q.y - 4.0 * q.x * q.y;
}

float bayer2(vec2 p) {
    return (bayerLevel(p) + 0.5) / 4.0;
}

float bayer4(vec2 p) {
    return (4.0 * bayerLevel(p) + bayerLevel(p / 2.0) + 0.5) / 16.0;
}

float bayer8(vec2 p) {
    return (16.0 * bayerLevel(p) + 4.0 * bayerLevel(p / 2.0) + bayerLevel(p / 4.0) + 0.5) / 64.0;
}

vec3 dither(vec3 c, vec2 p, float levels) {
    float steps = max(levels, 2.0) - 1.0;
    float n = ign(p) + ign(p + vec2(5.588238)) - 1.0;
    return clamp(floor(c * steps + n + 0.5) / steps, 0.0, 1.0);
}

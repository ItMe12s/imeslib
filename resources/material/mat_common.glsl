vec2 matNorm(vec2 local, vec4 quad) {
    return (local - quad.xy) / quad.zw;
}

vec2 uvClamp(vec2 uv, vec4 rect) {
    vec2 far = rect.xy + rect.zw;
    return clamp(uv, min(rect.xy, far), max(rect.xy, far));
}

float matSweep(vec2 n, float angle) {
    vec2 dir = vec2(cos(radians(angle)), sin(radians(angle)));
    return 0.5 + dot(n - 0.5, dir) / max(abs(dir.x) + abs(dir.y), 0.0001);
}

uniform float angle;
uniform float radius;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = (uv - u_anchor) * asp;
    float k = max(1.0 - length(p) / max(radius * u_px / u_resolution.y, 0.0001), 0.0);
    float a = radians(angle) * k * k;
    float c = cos(a);
    float s = sin(a);
    p = vec2(c * p.x - s * p.y, s * p.x + c * p.y);
    return sceneAt(u_anchor + p / asp);
}

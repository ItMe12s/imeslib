uniform vec2 offset;
uniform vec2 scale;
uniform float angle;
uniform int edge;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = (uv - u_anchor) * u_resolution - offset * u_px;
    float a = radians(angle);
    float c = cos(a);
    float s = sin(a);
    p = vec2(c * p.x + s * p.y, -s * p.x + c * p.y) / max(abs(scale), vec2(0.0001));
    vec2 src = p / u_resolution + u_anchor;
    if (edge == 1) src = 1.0 - abs(mod(src, 2.0) - 1.0);
    else if (edge == 2 && (src.x < 0.0 || src.y < 0.0 || src.x > 1.0 || src.y > 1.0))
        return vec4(0.0);
    return sceneAt(clamp(src, 0.0, 1.0));
}

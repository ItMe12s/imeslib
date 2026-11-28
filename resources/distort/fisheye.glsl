uniform float strength;
uniform float zoom;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = (uv - 0.5) * asp * 2.0;
    p *= (1.0 + strength * dot(p, p)) / max(zoom, 0.0001);
    return sceneAt(clamp(0.5 + p / asp * 0.5, 0.0, 1.0));
}

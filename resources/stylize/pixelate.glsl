uniform float size;
uniform float aspect;
uniform vec2 offset;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 cell = vec2(size * aspect, size) * u_px;
    vec2 p = uv * u_resolution - offset * u_px;
    vec2 center = (floor(p / cell) + 0.5) * cell + offset * u_px;
    return straightAlpha(texture2D(u_scene, clamp(center / u_resolution, 0.0, 1.0)));
}

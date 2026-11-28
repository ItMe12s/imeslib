uniform float radius;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 d = radius * u_sceneTexel;
    vec2 e = d * 2.0;
    vec4 edges = texture2D(u_scene, uv + vec2(e.x, 0.0)) + texture2D(u_scene, uv - vec2(e.x, 0.0)) +
        texture2D(u_scene, uv + vec2(0.0, e.y)) + texture2D(u_scene, uv - vec2(0.0, e.y));
    vec4 diagonals = texture2D(u_scene, uv + d) + texture2D(u_scene, uv - d) +
        texture2D(u_scene, uv + vec2(d.x, -d.y)) + texture2D(u_scene, uv + vec2(-d.x, d.y));
    return straightAlpha((edges + diagonals * 2.0) / 12.0);
}

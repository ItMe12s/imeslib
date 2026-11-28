uniform float offset;
uniform float radius;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 d = (offset + 0.5) * radius * u_sceneTexel;
    vec4 sum = texture2D(u_scene, uv + d) + texture2D(u_scene, uv - d) +
        texture2D(u_scene, uv + vec2(d.x, -d.y)) + texture2D(u_scene, uv + vec2(-d.x, d.y));
    return straightAlpha(sum * 0.25);
}

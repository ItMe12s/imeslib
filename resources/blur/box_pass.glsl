uniform vec2 direction;
uniform float radius;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 stride = direction * radius * u_sceneTexel;
    vec2 a = stride * 1.5;
    vec2 b = stride * 3.5;
    vec4 sum = texture2D(u_scene, uv) * 0.1111111111;
    sum += (texture2D(u_scene, uv + a) + texture2D(u_scene, uv - a)) * 0.2222222222;
    sum += (texture2D(u_scene, uv + b) + texture2D(u_scene, uv - b)) * 0.2222222222;
    return straightAlpha(sum);
}

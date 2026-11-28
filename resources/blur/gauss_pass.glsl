uniform vec2 direction;
uniform float radius;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 stride = direction * radius * u_sceneTexel;
    vec2 a = stride * 1.3846153846;
    vec2 b = stride * 3.2307692308;
    vec4 sum = texture2D(u_scene, uv) * 0.2270270270;
    sum += (texture2D(u_scene, uv + a) + texture2D(u_scene, uv - a)) * 0.3162162162;
    sum += (texture2D(u_scene, uv + b) + texture2D(u_scene, uv - b)) * 0.0702702703;
    return straightAlpha(sum);
}

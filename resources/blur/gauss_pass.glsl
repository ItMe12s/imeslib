uniform vec2 direction;
uniform float radius;

const float NEAR_OFFSET = 1.3846153846;
const float FAR_OFFSET = 3.2307692308;
const float CENTER_WEIGHT = 0.2270270270;
const float NEAR_WEIGHT = 0.3162162162;
const float FAR_WEIGHT = 0.0702702703;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 stride = direction * radius * u_sceneTexel;
    vec2 a = stride * NEAR_OFFSET;
    vec2 b = stride * FAR_OFFSET;
    vec4 sum = texture2D(u_scene, uv) * CENTER_WEIGHT;
    sum += (texture2D(u_scene, uv + a) + texture2D(u_scene, uv - a)) * NEAR_WEIGHT;
    sum += (texture2D(u_scene, uv + b) + texture2D(u_scene, uv - b)) * FAR_WEIGHT;
    return straightAlpha(sum);
}

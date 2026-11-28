uniform vec2 direction;
uniform float radius;

const float NEAR_OFFSET = 1.5;
const float FAR_OFFSET = 3.5;
const float CENTER_WEIGHT = 1.0 / 9.0;
const float TAP_WEIGHT = 2.0 / 9.0;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 stride = direction * radius * u_sceneTexel;
    vec2 a = stride * NEAR_OFFSET;
    vec2 b = stride * FAR_OFFSET;
    vec4 sum = texture2D(u_scene, uv) * CENTER_WEIGHT;
    sum += (texture2D(u_scene, uv + a) + texture2D(u_scene, uv - a)) * TAP_WEIGHT;
    sum += (texture2D(u_scene, uv + b) + texture2D(u_scene, uv - b)) * TAP_WEIGHT;
    return straightAlpha(sum);
}

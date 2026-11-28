#include "imes.imeslib/math.glsl"

uniform float radius;
uniform float amount;
uniform bool gray;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 d = radius * u_px * u_sceneTexel;
    vec4 sum = texture2D(u_scene, uv) * 4.0;
    sum += (texture2D(u_scene, uv + vec2(d.x, 0.0)) + texture2D(u_scene, uv - vec2(d.x, 0.0)) +
            texture2D(u_scene, uv + vec2(0.0, d.y)) + texture2D(u_scene, uv - vec2(0.0, d.y))) *
        2.0;
    sum += texture2D(u_scene, uv + d) + texture2D(u_scene, uv - d) +
        texture2D(u_scene, uv + vec2(d.x, -d.y)) + texture2D(u_scene, uv + vec2(-d.x, d.y));
    vec4 blur = straightAlpha(sum * 0.0625);
    vec3 rgb = (scene.rgb - blur.rgb) * amount + 0.5;
    if (gray) rgb = vec3(dot(rgb, LUMA));
    return vec4(clamp(rgb, 0.0, 1.0), scene.a);
}

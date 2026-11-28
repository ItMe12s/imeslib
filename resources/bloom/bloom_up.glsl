uniform sampler2D u_down;
uniform float radius;

vec3 tap(vec2 uv, float x, float y) {
    return texture2D(u_scene, uv + vec2(x, y) * radius * u_sceneTexel).rgb;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec3 sum = tap(uv, 0.0, 0.0) * 0.25;
    sum += (tap(uv, -1.0, 0.0) + tap(uv, 1.0, 0.0) + tap(uv, 0.0, -1.0) + tap(uv, 0.0, 1.0)) * 0.125;
    sum +=
        (tap(uv, -1.0, -1.0) + tap(uv, 1.0, -1.0) + tap(uv, -1.0, 1.0) + tap(uv, 1.0, 1.0)) * 0.0625;
    return vec4(sum + texture2D(u_down, uv).rgb, 1.0);
}

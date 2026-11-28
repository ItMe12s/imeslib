vec4 tap(vec2 uv, float x, float y) {
    return texture2D(u_scene, uv + vec2(x, y) * u_sceneTexel);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 sum = tap(uv, 0.0, 0.0) * 0.125;
    sum +=
        (tap(uv, -1.0, -1.0) + tap(uv, 1.0, -1.0) + tap(uv, -1.0, 1.0) + tap(uv, 1.0, 1.0)) * 0.125;
    sum += (tap(uv, -2.0, 0.0) + tap(uv, 2.0, 0.0) + tap(uv, 0.0, -2.0) + tap(uv, 0.0, 2.0)) * 0.0625;
    sum += (tap(uv, -2.0, -2.0) + tap(uv, 2.0, -2.0) + tap(uv, -2.0, 2.0) + tap(uv, 2.0, 2.0)) *
        0.03125;
    return vec4(straightAlpha(sum).rgb, 1.0);
}

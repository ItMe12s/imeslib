vec4 effect(vec4 scene, vec2 uv) {
    vec3 sum = vec3(0.0);
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            vec2 at = (vec2(float(x), float(y)) - 1.5) * 2.0 * u_sceneTexel;
            sum += texture2D(u_scene, uv + at).rgb;
        }
    }
    return vec4(sum / 16.0, 1.0);
}

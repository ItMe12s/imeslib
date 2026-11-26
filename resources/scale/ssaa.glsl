vec4 effect(vec4 scene, vec2 uv) {
    vec2 taps = clamp(ceil(u_texel / u_sceneTexel * 0.5 - 0.01), 1.0, 2.0);
    if (taps.x * taps.y == 1.0) return scene;
    vec4 sum = vec4(0.0);
    for (int i = 0; i < 2; i++) {
        if (float(i) >= taps.x) break;
        for (int j = 0; j < 2; j++) {
            if (float(j) >= taps.y) break;
            vec2 offset = ((vec2(float(i), float(j)) + 0.5) / taps - 0.5) * u_texel;
            sum += texture2D(u_scene, uv + offset);
        }
    }
    vec4 color = sum / (taps.x * taps.y);
    return u_transparent ? vec4(color.rgb / max(color.a, 0.0001), color.a) : color;
}

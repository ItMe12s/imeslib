uniform float width;
uniform vec4 color;
uniform float softness;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 o = u_sceneTexel * width * u_px;
    float l0 = dot(scene.rgb, vec3(0.2126, 0.7152, 0.0722));
    float maxA = 0.0;
    float sumA = 0.0;
    float maxL = 0.0;
    for (int i = 0; i < 8; i++) {
        float ang = float(i) * 0.78539816;
        vec4 s = texture2D(u_scene, uv + vec2(cos(ang), sin(ang)) * o);
        maxA = max(maxA, s.a);
        sumA += s.a;
        maxL = max(maxL, abs(dot(s.rgb, vec3(0.2126, 0.7152, 0.0722)) - l0));
    }
    if (u_transparent) {
        float ring = mix(maxA, sumA * 0.125, softness);
        float outline = ring * (1.0 - scene.a) * color.a;
        float a = scene.a + outline;
        return vec4((scene.rgb * scene.a + color.rgb * outline) / max(a, 0.0001), a);
    }
    float e = smoothstep(0.05, 0.15 + 0.4 * softness, maxL);
    return vec4(mix(scene.rgb, color.rgb, e * color.a), scene.a);
}

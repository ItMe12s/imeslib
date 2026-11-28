uniform float threshold;

const vec3 LOW_LUMA = vec3(0.299, 0.587, 0.114);

vec4 effect(vec4 scene, vec2 uv) {
    vec2 t = u_sceneTexel;
    float lumaNW = dot(texture2D(u_scene, uv + vec2(-t.x, t.y)).rgb, LOW_LUMA);
    float lumaNE = dot(texture2D(u_scene, uv + t).rgb, LOW_LUMA);
    float lumaSW = dot(texture2D(u_scene, uv - t).rgb, LOW_LUMA);
    float lumaSE = dot(texture2D(u_scene, uv + vec2(t.x, -t.y)).rgb, LOW_LUMA);
    float lumaM = dot(texture2D(u_scene, uv).rgb, LOW_LUMA);

    float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
    float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));
    if (lumaMax - lumaMin < max(1.0 / 16.0, lumaMax * threshold)) return scene;

    vec2 gradient =
        vec2((lumaNE + lumaSE) - (lumaNW + lumaSW), (lumaNW + lumaNE) - (lumaSW + lumaSE));
    float len = length(gradient);
    if (len < 0.0001) return scene;
    vec2 edge = vec2(-gradient.y, gradient.x) / len * t;

    vec4 inner = texture2D(u_scene, uv + edge * 0.5) + texture2D(u_scene, uv - edge * 0.5);
    vec4 outer = texture2D(u_scene, uv + edge * 1.5) + texture2D(u_scene, uv - edge * 1.5);
    vec4 wide = straightAlpha((inner + outer) * 0.25);
    float lumaWide = dot(wide.rgb, LOW_LUMA);
    if (lumaWide < lumaMin || lumaWide > lumaMax) return straightAlpha(inner * 0.5);
    return wide;
}

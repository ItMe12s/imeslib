uniform float strength;
uniform vec4 tint;
uniform int mode;

vec3 tap(vec2 uv, float x, float y) {
    return texture2D(u_scene, uv + vec2(x, y) * u_sceneTexel).rgb;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec3 sum = tap(uv, 0.0, 0.0) * 0.25;
    sum += (tap(uv, -1.0, 0.0) + tap(uv, 1.0, 0.0) + tap(uv, 0.0, -1.0) + tap(uv, 0.0, 1.0)) * 0.125;
    sum +=
        (tap(uv, -1.0, -1.0) + tap(uv, 1.0, -1.0) + tap(uv, -1.0, 1.0) + tap(uv, 1.0, 1.0)) * 0.0625;
    vec3 glow = sum * strength * tint.rgb;
    vec4 base = straightAlpha(texture2D(u_input, uv));
    vec3 src = base.rgb * base.a;
    vec3 rgb = src + glow;
    if (mode == 1) rgb = 1.0 - (1.0 - src) * (1.0 - min(glow, 1.0));
    float a = max(base.a, min(max(glow.r, max(glow.g, glow.b)), 1.0));
    return vec4(rgb / max(a, 0.0001), a);
}

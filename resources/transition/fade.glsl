uniform sampler2D to;
uniform vec4 to_rect;
uniform float progress;
uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    if (progress <= 0.0) return scene;
    vec4 t = texture2D(to, to_rect.xy + uv * to_rect.zw);
    float a = t.a + color.a * (1.0 - t.a);
    vec4 dest = vec4((t.rgb * t.a + color.rgb * color.a * (1.0 - t.a)) / max(a, 0.0001), a);
    return mix(scene, dest, min(progress, 1.0));
}

uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    float a = color.a + scene.a * (1.0 - color.a);
    vec3 rgb = (color.rgb * color.a + scene.rgb * scene.a * (1.0 - color.a)) / max(a, 0.0001);
    return vec4(rgb, a);
}

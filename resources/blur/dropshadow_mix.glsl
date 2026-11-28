uniform sampler2D u_blur;
uniform vec4 color;
uniform vec2 offset;
uniform float strength;
uniform float spread;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 src = straightAlpha(texture2D(u_input, uv));
    if (!u_transparent) return src;
    float amount = texture2D(u_blur, uv - offset * u_px / u_resolution).a;
    float shadow =
        clamp((1.0 - pow(1.0 - clamp(amount, 0.0, 1.0), spread)) * strength * color.a, 0.0, 1.0);
    float a = src.a + shadow * (1.0 - src.a);
    vec3 rgb = (src.rgb * src.a + color.rgb * shadow * (1.0 - src.a)) / max(a, 0.0001);
    return vec4(rgb, a);
}

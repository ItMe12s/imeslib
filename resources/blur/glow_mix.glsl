uniform sampler2D u_blur;
uniform vec4 color;
uniform float strength;
uniform float spread;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 src = straightAlpha(texture2D(u_input, uv));
    vec4 blur = texture2D(u_blur, uv);
    float amount = u_transparent ? blur.a : dot(blur.rgb, vec3(0.299, 0.587, 0.114));
    float glow =
        clamp((1.0 - pow(1.0 - clamp(amount, 0.0, 1.0), spread)) * strength * color.a, 0.0, 1.0);
    if (!u_transparent) return vec4(src.rgb + color.rgb * glow, src.a);
    float a = src.a + glow * (1.0 - src.a);
    vec3 rgb = (src.rgb * src.a + color.rgb * glow * (1.0 - src.a)) / max(a, 0.0001);
    return vec4(rgb, a);
}

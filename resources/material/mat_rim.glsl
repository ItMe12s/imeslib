uniform float angle;
uniform float width;
uniform vec4 color;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 lo = min(u_uvRect.xy, u_uvRect.xy + u_uvRect.zw);
    vec2 hi = max(u_uvRect.xy, u_uvRect.xy + u_uvRect.zw);
    vec2 reach = vec2(cos(radians(angle)), sin(radians(angle))) * u_uvRect.zw / u_quad.zw * width;
    float cover = 0.0;
    for (int i = 1; i <= 3; i++) {
        vec2 tap = uv + reach * (float(i) / 3.0);
        if (tap == clamp(tap, lo, hi)) cover += texture2D(CC_Texture0, tap).a / 3.0;
    }
    float rim = src.a * (1.0 - cover);
    return vec4(src.rgb + color.rgb * color.a * rim, src.a);
}

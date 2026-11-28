uniform float amplitude;
uniform float frequency;
uniform float speed;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 lo = min(u_uvRect.xy, u_uvRect.xy + u_uvRect.zw);
    vec2 hi = max(u_uvRect.xy, u_uvRect.xy + u_uvRect.zw);
    vec2 n = (local - u_quad.xy) / u_quad.zw;
    vec2 away = min(local - u_quad.xy, u_quad.xy + u_quad.zw - local);
    float mask = clamp(min(away.x, away.y) / max(amplitude, 0.0001), 0.0, 1.0);
    mask = mask * mask * (3.0 - 2.0 * mask);
    float t = u_time * speed;
    vec2 warp = vec2(
        sin(n.y * frequency * 6.2831853 + t),
        sin(n.x * frequency * 6.2831853 * 1.13 + t * 1.27)
    );
    vec2 tap = clamp(uv + warp * mask * amplitude * u_uvRect.zw / u_quad.zw, lo, hi);
    return v_color * texture2D(CC_Texture0, tap);
}

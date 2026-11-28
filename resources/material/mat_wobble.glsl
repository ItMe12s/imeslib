#include "imes.imeslib/mat_common.glsl"
#include "imes.imeslib/math.glsl"

uniform float amplitude;
uniform float frequency;
uniform float speed;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = matNorm(local, u_quad);
    vec2 away = min(local - u_quad.xy, u_quad.xy + u_quad.zw - local);
    float mask = clamp(min(away.x, away.y) / max(amplitude, 0.0001), 0.0, 1.0);
    mask = mask * mask * (3.0 - 2.0 * mask);
    float t = u_time * speed;
    vec2 warp = vec2(sin(n.y * frequency * TAU + t), sin(n.x * frequency * TAU * 1.13 + t * 1.27));
    vec2 tap = uvClamp(uv + warp * mask * amplitude * u_uvRect.zw / u_quad.zw, u_uvRect);
    return v_color * texture2D(CC_Texture0, tap);
}

#include "imes.imeslib/mat_common.glsl"

uniform float size;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = clamp(matNorm(local, u_quad), 0.0, 1.0);
    vec2 cells = max(floor(u_quad.zw / max(size, 0.001)), 1.0);
    vec2 snapped = (min(floor(n * cells), cells - 1.0) + 0.5) / cells;
    return v_color * texture2D(CC_Texture0, u_uvRect.xy + snapped * u_uvRect.zw);
}

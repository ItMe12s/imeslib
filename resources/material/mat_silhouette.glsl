uniform vec4 color;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    return vec4(color.rgb * color.a, color.a) * src.a;
}

uniform vec4 flashcolor;
uniform float amount;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    return vec4(mix(src.rgb, flashcolor.rgb * src.a, amount * flashcolor.a), src.a);
}

uniform sampler2D u_rays;
uniform float exposure;
uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 base = straightAlpha(texture2D(u_input, uv));
    return vec4(base.rgb + texture2D(u_rays, uv).rgb * exposure * color.rgb, base.a);
}

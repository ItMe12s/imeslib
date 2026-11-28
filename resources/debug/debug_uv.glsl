uniform vec4 gridcolor;
uniform float linewidth;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 g = abs(fract(uv * 10.0 + 0.5) - 0.5) * 0.1 * u_resolution;
    float w = 0.5 * max(linewidth * u_px, 1.0);
    float line = 1.0 - smoothstep(w - 0.5, w + 0.5, min(g.x, g.y));
    vec3 rgb = mix(vec3(uv, 0.0), gridcolor.rgb, line * gridcolor.a);
    return vec4(rgb, 1.0);
}

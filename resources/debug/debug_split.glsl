uniform sampler2D other;
uniform vec4 other_rect;
uniform float position;
uniform vec4 linecolor;
uniform float angle;
uniform float linewidth;

vec4 effect(vec4 scene, vec2 uv) {
    float a = radians(angle);
    float s = dot((uv - vec2(position, 0.5)) * u_resolution, vec2(cos(a), sin(a)));
    vec4 o = straightAlpha(texture2D(other, other_rect.xy + uv * other_rect.zw));
    vec4 c = mix(scene, o, smoothstep(-0.5, 0.5, s));
    float line = 1.0 - smoothstep(0.0, 1.0, abs(s) - 0.5 * linewidth * u_px);
    vec3 rgb = mix(c.rgb, linecolor.rgb, line * linecolor.a);
    return vec4(rgb, max(c.a, line * linecolor.a));
}

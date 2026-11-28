uniform float speed;
uniform float width;
uniform float angle;
uniform vec4 color;
uniform float interval;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec2 n = (local - u_quad.xy) / u_quad.zw;
    vec2 dir = vec2(cos(radians(angle)), sin(radians(angle)));
    float s = 0.5 + dot(n - 0.5, dir) / max(abs(dir.x) + abs(dir.y), 0.0001);
    float sweep = 1.0 / max(speed, 0.0001);
    float pos = mod(u_time, sweep + interval) * speed;
    float center = pos * (1.0 + 2.0 * width) - width;
    float glint = 1.0 - smoothstep(0.0, width, abs(s - center));
    return vec4(src.rgb + color.rgb * color.a * glint * src.a, src.a);
}

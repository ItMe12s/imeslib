uniform float speed;
uniform float width;
uniform float angle;
uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    float a = radians(angle);
    vec2 dir = vec2(cos(a), sin(a));
    float w = max(width * u_px, 1.0);
    float ext = 0.5 * dot(u_resolution, abs(dir)) + w;
    float c = mix(-ext, ext, fract(u_time * speed));
    float band = 1.0 - smoothstep(0.0, w, abs(dot((uv - 0.5) * u_resolution, dir) - c));
    return vec4(mix(scene.rgb, color.rgb, band * color.a), scene.a);
}

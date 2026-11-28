uniform float interval;
uniform float duration;
uniform float width;
uniform float angle;
uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    float a = radians(angle);
    vec2 dir = vec2(cos(a), sin(a));
    float w = max(width * u_px, 1.0);
    float ext = 0.5 * dot(u_resolution, abs(dir)) + w;
    float t = mod(u_time, max(interval, duration)) / max(duration, 0.0001);
    float c = mix(-ext, ext, t);
    float band =
        (1.0 - smoothstep(0.0, w, abs(dot((uv - 0.5) * u_resolution, dir) - c))) * step(t, 1.0);
    return vec4(mix(scene.rgb, color.rgb, band * color.a), scene.a);
}

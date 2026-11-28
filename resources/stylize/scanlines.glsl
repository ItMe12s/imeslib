uniform float count;
uniform float size;
uniform float amount;
uniform float speed;
uniform float thickness;

vec4 effect(vec4 scene, vec2 uv) {
    float period = count > 0.0 ? u_resolution.y / count : max(size, 1.0) * u_px;
    float aa = clamp(1.0 / period, 0.02, 0.5);
    float fc = abs(fract(uv.y * u_resolution.y / period + u_time * speed) - 0.5) * 2.0;
    float dark = clamp((thickness - fc) / (2.0 * aa) + 0.5, 0.0, 1.0);
    return vec4(scene.rgb * (1.0 - amount * dark), scene.a);
}

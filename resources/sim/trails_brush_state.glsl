uniform float decay;
uniform float brush;
uniform float radius;

vec4 effect(vec4 scene, vec2 uv) {
    float m = texture2D(u_prev, uv).r;
    m = max(m * pow(max(decay, 0.0001), u_delta * 60.0) - 1.0 / 255.0, 0.0);
    float d = length((uv - u_anchor) * u_resolution) / u_px;
    float shape = brush * (1.0 - smoothstep(radius * 0.4, radius, d));
    return vec4(max(m, shape), 0.0, 0.0, 1.0);
}

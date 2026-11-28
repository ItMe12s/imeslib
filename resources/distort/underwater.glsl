uniform float strength;
uniform float frequency;
uniform float speed;
uniform vec4 tint;
uniform float depth;
uniform float caustics;

const float TINT_GAIN = 1.7;
const float TINT_LIFT = 0.08;
const float CAUSTIC_SHARP = 6.0;
const float CAUSTIC_GAIN = 0.6;
const float VIGNETTE = 0.18;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = uv * asp;
    float t = u_time * speed;
    vec2 off = vec2(sin(p.y * frequency + t), sin(p.x * frequency * 1.3 - t * 1.2)) * strength *
        u_px / u_resolution.y;
    vec4 c = sceneAt(uv + off / asp);
    float k = depth * tint.a;
    vec3 rgb = mix(c.rgb, c.rgb * tint.rgb * TINT_GAIN + tint.rgb * TINT_LIFT, k);
    float cs = sin(p.x * 9.0 + t) + sin(p.y * 11.0 - t * 1.3) + sin((p.x + p.y) * 7.0 + t * 0.7);
    rgb += tint.rgb * pow(max(1.0 - abs(cs) * 0.5, 0.0), CAUSTIC_SHARP) * caustics * CAUSTIC_GAIN;
    vec2 v = (uv - 0.5) * 2.0;
    rgb *= 1.0 - VIGNETTE * dot(v, v) * k;
    return vec4(rgb, c.a);
}

uniform vec4 key;
uniform float tolerance;
uniform float softness;
uniform float spill;

const float SPILL_RANGE = 0.3;

vec2 cbcr(vec3 c) {
    return vec2(
        -0.168736 * c.r - 0.331264 * c.g + 0.5 * c.b, 0.5 * c.r - 0.418688 * c.g - 0.081312 * c.b
    );
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 kc = cbcr(key.rgb);
    vec2 c = cbcr(scene.rgb);
    float dist = length(c - kc);
    float keep = smoothstep(tolerance, tolerance + max(softness, 0.0001), dist);
    vec2 dir = kc / max(length(kc), 0.0001);
    float near = 1.0 - smoothstep(tolerance, tolerance + SPILL_RANGE, dist);
    vec2 d = -max(dot(c, dir), 0.0) * dir * spill * near;
    vec3 rgb = scene.rgb + vec3(1.402 * d.y, -0.344136 * d.x - 0.714136 * d.y, 1.772 * d.x);
    return vec4(clamp(rgb, 0.0, 1.0), scene.a * keep);
}

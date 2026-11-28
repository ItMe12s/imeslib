uniform float amount;
uniform float radius;
uniform float softness;
uniform float roundness;
uniform vec4 color;
uniform int mode;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 aspect = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = (uv - u_anchor) * 2.0 * mix(vec2(1.0), aspect, roundness);
    float d = length(p);
    float v;
    if (mode == 0) {
        v = smoothstep(radius, radius + max(softness, 0.0001), d);
    }
    else {
        float x = d * 0.5 / max(radius * (0.5 + softness), 0.01);
        float k = 1.0 + x * x;
        v = 1.0 - 1.0 / (k * k);
    }
    return vec4(mix(scene.rgb, color.rgb, clamp(v * amount * color.a, 0.0, 1.0)), scene.a);
}

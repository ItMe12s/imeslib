uniform float levels;
uniform float gamma;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float n = max(levels, 2.0) - 1.0;
    float g = max(gamma, 0.01);
    vec3 c = pow(max(scene.rgb, 0.0), vec3(1.0 / g));
    c = floor(c * n + 0.5) / n;
    c = pow(c, vec3(g));
    return vec4(mix(scene.rgb, c, amount), scene.a);
}

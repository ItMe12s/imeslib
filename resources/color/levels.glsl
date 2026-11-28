uniform float inBlack;
uniform float inWhite;
uniform float gamma;
uniform float outBlack;
uniform float outWhite;

vec4 effect(vec4 scene, vec2 uv) {
    vec3 c = (scene.rgb - inBlack) / max(inWhite - inBlack, 0.0001);
    c = pow(clamp(c, 0.0, 1.0), vec3(1.0 / max(gamma, 0.01)));
    return vec4(mix(vec3(outBlack), vec3(outWhite), c), scene.a);
}

uniform float amount;

const mat3 SEPIA = mat3(0.393, 0.769, 0.189, 0.349, 0.686, 0.168, 0.272, 0.534, 0.131);

vec4 effect(vec4 scene, vec2 uv) {
    vec3 c = scene.rgb;
    return vec4(mix(c, c * SEPIA, amount), scene.a);
}

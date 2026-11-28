uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    return vec4(mix(scene.rgb, 1.0 - scene.rgb, amount), scene.a);
}

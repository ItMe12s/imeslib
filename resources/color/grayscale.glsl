uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float y = dot(scene.rgb, vec3(0.2126, 0.7152, 0.0722));
    return vec4(mix(scene.rgb, vec3(y), amount), scene.a);
}

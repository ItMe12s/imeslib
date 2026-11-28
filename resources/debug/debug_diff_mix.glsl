uniform float gain;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 prev = prevAt(uv);
    return vec4(clamp(abs(scene.rgb - prev.rgb) * gain, 0.0, 1.0), 1.0);
}

uniform float threshold;

vec4 effect(vec4 scene, vec2 uv) {
    float luma = dot(scene.rgb, vec3(0.299, 0.587, 0.114));
    return vec4(scene.rgb * smoothstep(threshold, threshold + 0.2, luma), 1.0);
}

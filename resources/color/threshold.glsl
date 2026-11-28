uniform float threshold;
uniform float softness;
uniform vec4 low;
uniform vec4 high;

vec4 effect(vec4 scene, vec2 uv) {
    float y = dot(scene.rgb, vec3(0.2126, 0.7152, 0.0722));
    float t = smoothstep(threshold - softness, threshold + softness + 0.0001, y);
    return vec4(mix(low.rgb, high.rgb, t), scene.a);
}

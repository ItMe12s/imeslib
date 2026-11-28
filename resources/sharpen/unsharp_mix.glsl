uniform float amount;
uniform float threshold;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 src = straightAlpha(texture2D(u_input, uv));
    vec3 diff = src.rgb - scene.rgb;
    float luma = abs(dot(diff, vec3(0.2126, 0.7152, 0.0722)));
    float gate = smoothstep(threshold, threshold * 2.0 + 0.0001, luma);
    return vec4(src.rgb + diff * amount * gate, src.a);
}

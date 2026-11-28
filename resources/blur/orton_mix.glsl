uniform sampler2D u_blur;
uniform float amount;
uniform float lift;
uniform vec4 highlights;
uniform vec4 shadows;
uniform float saturation;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 base = straightAlpha(texture2D(u_input, uv));
    vec3 glow = pow(max(straightAlpha(texture2D(u_blur, uv)).rgb, 0.0), vec3(1.0 / max(lift, 0.01)));
    float luma = dot(glow, vec3(0.299, 0.587, 0.114));
    glow = mix(vec3(luma), glow, saturation);
    glow *= mix(shadows.rgb, highlights.rgb, smoothstep(0.2, 0.8, luma));
    vec3 rgb = 1.0 - (1.0 - base.rgb) * (1.0 - clamp(glow, 0.0, 1.0) * amount);
    return vec4(rgb, base.a);
}

uniform float angle;
uniform float strength;
uniform float depth;
uniform float amount;

float lumaAt(vec2 p) {
    return dot(texture2D(u_scene, p).rgb, vec3(0.2126, 0.7152, 0.0722));
}

vec4 effect(vec4 scene, vec2 uv) {
    float a = radians(angle);
    vec2 o = vec2(cos(a), sin(a)) * depth * u_px * u_sceneTexel;
    float e = clamp(0.5 + (lumaAt(uv + o) - lumaAt(uv - o)) * strength, 0.0, 1.0);
    return vec4(mix(scene.rgb, vec3(e), amount), scene.a);
}

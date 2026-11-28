uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 pv = prevAt(uv);
    float k = pow(clamp(amount, 0.0, 1.0), u_delta * 60.0);
    vec4 sp = vec4(scene.rgb * scene.a, scene.a);
    vec4 pp = vec4(pv.rgb * pv.a, pv.a);
    vec4 diff = pp - sp;
    vec4 o = sp + sign(diff) * max(abs(diff) * k - 1.0 / 255.0, 0.0);
    return vec4(min(o.rgb, o.a) / max(o.a, 0.0001), o.a);
}

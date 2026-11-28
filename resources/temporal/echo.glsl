uniform float rate;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    float r = max(rate, 0.0001);
    vec4 pv = prevAt(uv);
    if (fract(u_time * r) >= u_delta * r) return pv;
    vec4 sp = vec4(scene.rgb * scene.a, scene.a);
    vec4 pp = vec4(pv.rgb * pv.a, pv.a);
    vec4 diff = pp - sp;
    vec4 o = sp + sign(diff) * max(abs(diff) * amount - 1.0 / 255.0, 0.0);
    return vec4(min(o.rgb, o.a) / max(o.a, 0.0001), o.a);
}

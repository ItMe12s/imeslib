uniform float decay;
uniform int mode;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 pv = prevAt(uv);
    float d = pow(max(decay, 0.0001), u_delta * 60.0);
    vec4 pp = max(vec4(pv.rgb * pv.a, pv.a) * d - 1.0 / 255.0, 0.0);
    vec4 sp = vec4(scene.rgb * scene.a, scene.a);
    vec4 o = mode == 1 ? min(sp + pp, 1.0) : max(sp, pp);
    return vec4(min(o.rgb, o.a) / max(o.a, 0.0001), o.a);
}

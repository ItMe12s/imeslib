uniform float hold;
uniform float zoom;

vec4 effect(vec4 scene, vec2 uv) {
    if (hold <= 0.0) return scene;
    float z = pow(max(zoom, 0.0001), u_delta);
    vec2 q = clamp(u_anchor + (uv - u_anchor) / z, 0.0, 1.0);
    vec4 pv = prevAt(q);
    vec4 sp = vec4(scene.rgb * scene.a, scene.a);
    vec4 pp = vec4(pv.rgb * pv.a, pv.a);
    vec4 o = mix(sp, pp, min(hold, 1.0));
    return vec4(min(o.rgb, o.a) / max(o.a, 0.0001), o.a);
}

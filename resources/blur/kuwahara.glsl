uniform float spread;

void quadrant(vec2 uv, vec2 dir, inout vec4 best, inout float bestVar) {
    vec4 sum = vec4(0.0);
    float l1 = 0.0;
    float l2 = 0.0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            vec4 c =
                texture2D(u_scene, uv + vec2(float(i), float(j)) * dir * spread * u_px * u_sceneTexel);
            float l = dot(c.rgb, vec3(0.299, 0.587, 0.114));
            sum += c;
            l1 += l;
            l2 += l * l;
        }
    }
    l1 /= 9.0;
    float v = max(l2 / 9.0 - l1 * l1, 0.0);
    if (v < bestVar) {
        bestVar = v;
        best = sum / 9.0;
    }
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 best = vec4(0.0);
    float bestVar = 1000000.0;
    quadrant(uv, vec2(1.0, 1.0), best, bestVar);
    quadrant(uv, vec2(-1.0, 1.0), best, bestVar);
    quadrant(uv, vec2(1.0, -1.0), best, bestVar);
    quadrant(uv, vec2(-1.0, -1.0), best, bestVar);
    return straightAlpha(best);
}

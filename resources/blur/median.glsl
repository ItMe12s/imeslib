uniform float radius;

void sortPair(inout vec4 a, inout vec4 b) {
    vec4 lo = min(a, b);
    b = max(a, b);
    a = lo;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 o = radius * u_px * u_sceneTexel;
    vec4 v0 = texture2D(u_scene, uv + vec2(-o.x, -o.y));
    vec4 v1 = texture2D(u_scene, uv + vec2(0.0, -o.y));
    vec4 v2 = texture2D(u_scene, uv + vec2(o.x, -o.y));
    vec4 v3 = texture2D(u_scene, uv + vec2(-o.x, 0.0));
    vec4 v4 = texture2D(u_scene, uv);
    vec4 v5 = texture2D(u_scene, uv + vec2(o.x, 0.0));
    vec4 v6 = texture2D(u_scene, uv + vec2(-o.x, o.y));
    vec4 v7 = texture2D(u_scene, uv + vec2(0.0, o.y));
    vec4 v8 = texture2D(u_scene, uv + vec2(o.x, o.y));
    sortPair(v0, v1);
    sortPair(v3, v4);
    sortPair(v6, v7);
    sortPair(v1, v2);
    sortPair(v4, v5);
    sortPair(v7, v8);
    sortPair(v0, v1);
    sortPair(v3, v4);
    sortPair(v6, v7);
    sortPair(v0, v3);
    sortPair(v5, v8);
    sortPair(v4, v7);
    sortPair(v3, v6);
    sortPair(v1, v4);
    sortPair(v2, v5);
    sortPair(v4, v7);
    sortPair(v4, v2);
    sortPair(v6, v4);
    sortPair(v4, v2);
    return straightAlpha(v4);
}

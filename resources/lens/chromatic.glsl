uniform float strength;
uniform float falloff;
uniform int direction;
uniform float angle;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 d = (uv - u_anchor) * u_resolution;
    float len = length(d);
    float t = len / (0.5 * length(u_resolution));
    vec2 dir = vec2(cos(radians(angle)), sin(radians(angle)));
    if (direction == 0) dir = d / max(len, 0.0001);
    vec2 off = dir * strength * u_px * pow(t, max(falloff, 0.0001)) * u_sceneTexel;
    vec4 r = texture2D(u_scene, uv + off);
    vec4 g = texture2D(u_scene, uv);
    vec4 b = texture2D(u_scene, uv - off);
    return straightAlpha(vec4(r.r, g.g, b.b, (r.a + g.a + b.a) / 3.0));
}

uniform float k1;
uniform float k2;
uniform float zoom;
uniform vec4 fill;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 aspect = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = (uv - u_anchor) * aspect * 2.0;
    float r2 = dot(p, p);
    p *= (1.0 + k1 * r2 + k2 * r2 * r2) / max(zoom, 0.01);
    vec2 src = u_anchor + p / (aspect * 2.0);
    vec4 c = straightAlpha(texture2D(u_scene, clamp(src, 0.0, 1.0)));
    vec2 outside = step(vec2(0.0), -src) + step(vec2(1.0), src);
    float clipped = step(0.5, outside.x + outside.y) * step(0.0001, fill.a);
    return mix(c, fill, clipped);
}

uniform float strength;
uniform float radius;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = (uv - u_anchor) * asp;
    float d = length(p);
    float r = max(radius * u_px / u_resolution.y, 0.0001);
    if (d < r && d > 0.0) {
        float e = 1.0 - strength * (strength > 0.0 ? 0.75 : 1.5);
        p *= r * pow(d / r, e) / d;
    }
    return sceneAt(u_anchor + p / asp);
}

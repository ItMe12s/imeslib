uniform float strength;
uniform float radius;

const float PINCH_GAIN = 0.75;
const float BULGE_GAIN = 1.5;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = (uv - u_anchor) * asp;
    float d = length(p);
    float r = max(radius * u_px / u_resolution.y, 0.0001);
    if (d < r && d > 0.0) {
        float e = 1.0 - strength * (strength > 0.0 ? PINCH_GAIN : BULGE_GAIN);
        p *= r * pow(d / r, e) / d;
    }
    return sceneAt(u_anchor + p / asp);
}

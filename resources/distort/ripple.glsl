uniform float frequency;
uniform float speed;
uniform float strength;
uniform float decay;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = (uv - u_anchor) * asp;
    float d = length(p);
    vec2 dir = p / max(d, 0.0001);
    float k =
        sin(d * frequency - u_time * speed) * strength * u_px / u_resolution.y * exp(-d * decay);
    return sceneAt(uv + dir * k / asp);
}

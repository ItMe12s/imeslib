uniform float amplitude;
uniform float frequency;
uniform float speed;
uniform int direction;

vec4 effect(vec4 scene, vec2 uv) {
    float aspect = u_resolution.x / u_resolution.y;
    float a = amplitude * u_px / u_resolution.y;
    float tau = 6.28318530718;
    vec2 off = vec2(0.0);
    if (direction != 1) off.x = a * sin(uv.y * frequency * tau + u_time * speed) / aspect;
    if (direction != 0) off.y = a * sin(uv.x * aspect * frequency * tau + u_time * speed);
    return sceneAt(uv + off);
}

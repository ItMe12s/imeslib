uniform int mode;
uniform float position;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv;
    if (mode == 0) p.x = p.x > position ? 2.0 * position - p.x : p.x;
    else if (mode == 1) p.x = p.x < position ? 2.0 * position - p.x : p.x;
    else if (mode == 2) p.y = p.y < position ? 2.0 * position - p.y : p.y;
    else if (mode == 3) p.y = p.y > position ? 2.0 * position - p.y : p.y;
    else p = position - abs(p - position);
    return sceneAt(p);
}

uniform vec2 count;
uniform bool mirror;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 t = uv * max(count, vec2(0.0001));
    t = mirror ? 1.0 - abs(mod(t, 2.0) - 1.0) : fract(t);
    return sceneAt(t);
}

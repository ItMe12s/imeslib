const int MAX_LAYERS = 3;
const float LAYER_SCALE = 0.7;
const vec2 LAYER_SHIFT = vec2(11.3, 5.7);
const float LAYER_FADE = 0.3;
const float REF_HEIGHT = 1080.0;

vec2 layerBase(vec2 uv, float density) {
    return uv * u_resolution / u_resolution.y * density;
}

float layerAA(float density) {
    return density / u_resolution.y;
}

float spriteSize(float size, float density, float cap) {
    return min(size * density / REF_HEIGHT, cap);
}

vec2 layerCoord(vec2 base, int i, out float k) {
    k = 1.0 + LAYER_SCALE * float(i);
    return base * k + float(i) * LAYER_SHIFT;
}

float layerFade(int i) {
    return 1.0 - LAYER_FADE * float(i);
}

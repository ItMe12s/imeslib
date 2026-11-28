#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/shape.glsl"

float particle(vec2 p, vec2 vel, float t, float size, float aa) {
    vec2 id = floor(p);
    vec2 h = hash22(id);
    float life = fract(t * (0.7 + 0.6 * h.y) + hash12(id + vec2(17.3, 5.9)));
    vec2 pos = 0.5 + (h - 0.5) * 0.4 + vel * (life - 0.5);
    float alive = smoothstep(0.0, 0.2, life) * (1.0 - smoothstep(0.8, 1.0, life));
    return fill(length(fract(p) - pos) - size * (0.6 + 0.4 * h.y), aa) * alive;
}

float dust(vec2 p, float t, float aa) {
    return particle(p, vec2(0.15, 0.1), t * 0.2, 0.08, aa);
}

float embers(vec2 p, float t, float aa) {
    float flicker = 0.7 + 0.3 * sin(t * 9.0 + hash12(floor(p)) * 6.28318530718);
    return particle(p, vec2(0.1, 0.4), t * 0.5, 0.06, aa) * flicker;
}

float snow(vec2 p, float t, float aa) {
    return particle(p, vec2(0.1, -0.3), t * 0.3, 0.1, aa);
}

float rain(vec2 p, float t, float aa) {
    return particle(vec2(p.x, p.y * 0.15), vec2(-0.05, -0.4), t * 1.5, 0.05, aa);
}

float stars(vec2 p, float t, float aa) {
    return particle(p, vec2(0.0), t * 0.1, 0.1, aa);
}

float warpStars(vec2 p, float t, float aa) {
    float sum = 0.0;
    for (int i = 0; i < 4; i++) {
        float z = fract(t * 0.2 + float(i) * 0.25);
        float k = mix(30.0, 1.0, z);
        vec2 q = p * k + float(i) * vec2(7.3, 3.1);
        sum += particle(q, vec2(0.0), 0.0, 0.1, aa * k) * 4.0 * z * (1.0 - z);
    }
    return min(sum, 1.0);
}

float sparks(vec2 p, float t, float aa) {
    return particle(p, vec2(0.4, 0.3), t * 2.0, 0.03, aa);
}

float glitter(vec2 p, float t, float aa) {
    float f = particle(p, vec2(0.0), t * 0.7, 0.12, aa);
    return f * f;
}

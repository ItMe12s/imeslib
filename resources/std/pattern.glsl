#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/shape.glsl"

float checker(vec2 p) {
    return mod(floor(p.x) + floor(p.y), 2.0);
}

float stripes(float x, float duty, float aa) {
    return fill(abs(fract(x) - 0.5) - 0.5 * duty, aa);
}

float gridLines(vec2 p, float width, float aa) {
    vec2 e = 0.5 - abs(fract(p) - 0.5);
    return fill(min(e.x, e.y) - 0.5 * width, aa);
}

float dots(vec2 p, float radius, float aa) {
    return fill(length(fract(p) - 0.5) - radius, aa);
}

float zigzag(vec2 p, float width, float aa) {
    float dy = fract(p.y - (abs(fract(p.x) - 0.5) - 0.25) + 0.5) - 0.5;
    return fill(abs(dy) * 0.70710678 - 0.5 * width, aa);
}

float rings(vec2 p, float width, float aa) {
    return stripes(length(p), width, aa);
}

float spiral(vec2 p, float arms, float density, float width, float aa) {
    return stripes(length(p) * density - arms * angleOf(p) / 6.28318530718, width, aa);
}

float sunburst(vec2 p, float rays, float duty, float aa) {
    return stripes(angleOf(p) / 6.28318530718 * rays, duty, aa);
}

vec4 hexCell(vec2 p) {
    vec2 s = vec2(1.0, 1.7320508);
    vec2 a = mod(p, s) - 0.5 * s;
    vec2 b = mod(p - 0.5 * s, s) - 0.5 * s;
    vec2 g = dot(a, a) < dot(b, b) ? a : b;
    vec2 id = floor(vec2((p.x - g.x) * 2.0, (p.y - g.y) / 0.8660254) + 0.5);
    vec2 q = abs(g);
    return vec4(id, 0.5 - max(q.x, dot(q, vec2(0.5, 0.8660254))), length(g));
}

float truchet(vec2 p, float width, float aa) {
    vec2 f = fract(p);
    if (hash12(floor(p)) > 0.5) f.x = 1.0 - f.x;
    float d = min(abs(length(f) - 0.5), abs(length(f - 1.0) - 0.5));
    return fill(d - 0.5 * width, aa);
}

vec3 brick(vec2 p, float mortar, float aa) {
    float row = floor(p.y);
    vec2 q = vec2(p.x + 0.5 * mod(row, 2.0), p.y);
    vec2 f = fract(q);
    vec2 e = min(f, 1.0 - f);
    return vec3(floor(q.x), row, fill(mortar - min(e.x, e.y), aa));
}

vec3 voronoiEdge(vec2 p) {
    vec2 ip = floor(p);
    vec2 fp = fract(p);
    float f1 = 8.0;
    float f2 = 8.0;
    vec2 best = vec2(0.0);
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            vec2 g = vec2(float(i), float(j));
            float d = length(g + hash22(ip + g) - fp);
            if (d < f1) {
                f2 = f1;
                f1 = d;
                best = ip + g;
            }
            else if (d < f2) {
                f2 = d;
            }
        }
    }
    return vec3(f1, f2 - f1, hash12(best + vec2(3.7, 9.1)));
}

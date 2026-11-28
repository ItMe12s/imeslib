#include "imes.imeslib/math.glsl"

// 2D
float sdCircle(vec2 p, float r) {
    return length(p) - r;
}

float sdBox(vec2 p, vec2 b) {
    vec2 d = abs(p) - b;
    return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0);
}

float sdRoundBox(vec2 p, vec2 b, float r) {
    return sdBox(p, b - vec2(r)) - r;
}

float sdSegment(vec2 p, vec2 a, vec2 b) {
    vec2 pa = p - a;
    vec2 ba = b - a;
    float h = clamp(dot(pa, ba) / max(dot(ba, ba), 0.000001), 0.0, 1.0);
    return length(pa - ba * h);
}

float angleOf(vec2 p) {
    return dot(p, p) < 0.000000000001 ? 0.0 : atan(p.y, p.x);
}

float sdTriangle(vec2 p, vec2 a, vec2 b, vec2 c) {
    float d = min(min(sdSegment(p, a, b), sdSegment(p, b, c)), sdSegment(p, c, a));
    float o = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    float s1 = ((b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x)) * o;
    float s2 = ((c.x - b.x) * (p.y - b.y) - (c.y - b.y) * (p.x - b.x)) * o;
    float s3 = ((a.x - c.x) * (p.y - c.y) - (a.y - c.y) * (p.x - c.x)) * o;
    return min(min(s1, s2), s3) >= 0.0 ? -d : d;
}

float sdNGon(vec2 p, float r, float n) {
    float an = TAU / n;
    float a = mod(angleOf(p.yx), an) - 0.5 * an;
    vec2 q = length(p) * vec2(cos(a), abs(sin(a)));
    float apothem = r * cos(0.5 * an);
    vec2 d = vec2(q.x - apothem, q.y - min(q.y, r * sin(0.5 * an)));
    return length(d) * sign(q.x - apothem);
}

float sdEquilateralTriangle(vec2 p, float r) {
    return sdNGon(p, r, 3.0);
}

float sdHexagon(vec2 p, float r) {
    return sdNGon(p, r, 6.0);
}

float sdStar(vec2 p, float r, float n, float ratio) {
    float an = PI / n;
    float a = abs(mod(angleOf(p.yx) + an, 2.0 * an) - an);
    vec2 q = length(p) * vec2(cos(a), sin(a));
    vec2 tip = vec2(r, 0.0);
    vec2 pit = r * ratio * vec2(cos(an), sin(an));
    vec2 e = pit - tip;
    float s = e.x * (q.y - tip.y) - e.y * (q.x - tip.x);
    return sdSegment(q, tip, pit) * (s * e.y > 0.0 ? -1.0 : 1.0);
}

float sdHeart(vec2 p, float s) {
    vec2 q = vec2(abs(p.x), p.y) / s + vec2(0.0, 0.78);
    vec2 v = q - vec2(0.0, SQRT1_2);
    vec2 r = vec2(v.x + v.y, v.y - v.x) * SQRT1_2;
    return min(sdBox(r, vec2(0.5)), length(q - vec2(0.5, 1.5) * SQRT1_2) - 0.5) * s;
}

float sdArc(vec2 p, float a, float r, float t) {
    p.x = abs(p.x);
    vec2 e = vec2(sin(a), cos(a));
    float side = e.x * p.y - e.y * p.x;
    return (side > 0.0 ? abs(length(p) - r) : length(p - r * e)) - t;
}

float sdPie(vec2 p, float a, float r) {
    p.x = abs(p.x);
    vec2 e = vec2(sin(a), cos(a));
    float m = length(p - e * clamp(dot(p, e), 0.0, r));
    float side = e.x * p.y - e.y * p.x;
    return max(length(p) - r, side > 0.0 ? -m : m);
}

float sdRing(vec2 p, float r, float t) {
    return abs(length(p) - r) - t;
}

float sdRhombus(vec2 p, vec2 b) {
    vec2 q = abs(p);
    float h = max(length(b), 0.000001);
    float side = (q.x * b.y + q.y * b.x - b.x * b.y) / h;
    return sdSegment(q, vec2(b.x, 0.0), vec2(0.0, b.y)) * sign(side);
}

float sdCross(vec2 p, vec2 b) {
    return min(sdBox(p, b), sdBox(p, b.yx));
}

float sdRoundedX(vec2 p, float w, float r) {
    vec2 q = abs(p);
    return length(q - vec2(min((q.x + q.y) * 0.5, w))) - r;
}

float sdVesica(vec2 p, float r, float d) {
    vec2 q = abs(p);
    float h = sqrt(max(r * r - d * d, 0.0));
    return q.y * d < h * (q.x + d) ? length(q + vec2(d, 0.0)) - r : length(q - vec2(0.0, h));
}

float sdMoon(vec2 p, float d, float ra, float rb) {
    return max(length(p) - ra, rb - length(p - vec2(d, 0.0)));
}

float sdEllipse(vec2 p, vec2 r) {
    vec2 q = p + vec2(0.00001);
    float k0 = length(q / r);
    float k1 = length(q / (r * r));
    return k0 * (k0 - 1.0) / k1;
}

float sdEgg(vec2 p, float h, float ra, float rb) {
    vec2 q = vec2(abs(p.x), p.y);
    float b = clamp((ra - rb) / max(h, 0.000001), -0.999, 0.999);
    vec2 n = vec2(sqrt(1.0 - b * b), b);
    float s = dot(q, vec2(-b, n.x));
    if (s < 0.0) return length(q) - ra;
    if (s > h * n.x) return length(q - vec2(0.0, h)) - rb;
    return dot(q, n) - ra;
}

// 3D
float sdSphere(vec3 p, float r) {
    return length(p) - r;
}

float sdBox(vec3 p, vec3 b) {
    vec3 d = abs(p) - b;
    return length(max(d, 0.0)) + min(max(d.x, max(d.y, d.z)), 0.0);
}

float sdRoundBox(vec3 p, vec3 b, float r) {
    return sdBox(p, b - vec3(r)) - r;
}

float sdTorus(vec3 p, vec2 t) {
    vec2 q = vec2(length(p.xz) - t.x, p.y);
    return length(q) - t.y;
}

float sdCapsule(vec3 p, vec3 a, vec3 b, float r) {
    vec3 pa = p - a;
    vec3 ba = b - a;
    float h = clamp(dot(pa, ba) / max(dot(ba, ba), 0.000001), 0.0, 1.0);
    return length(pa - ba * h) - r;
}

float sdCylinder(vec3 p, float h, float r) {
    vec2 d = abs(vec2(length(p.xz), p.y)) - vec2(r, h);
    return min(max(d.x, d.y), 0.0) + length(max(d, 0.0));
}

// Ops
float opUnion(float a, float b) {
    return min(a, b);
}

float opSmoothUnion(float a, float b, float k) {
    float h = max(k - abs(a - b), 0.0) / max(k, 0.000001);
    return min(a, b) - h * h * k * 0.25;
}

float opSubtraction(float a, float b) {
    return max(a, -b);
}

float opAnnular(float d, float r) {
    return abs(d) - r;
}

float opRound(float d, float r) {
    return d - r;
}

float opIntersection(float a, float b) {
    return max(a, b);
}

float opXor(float a, float b) {
    return max(min(a, b), -max(a, b));
}

float opMorph(float a, float b, float t) {
    return mix(a, b, t);
}

float opSmoothUnionCubic(float a, float b, float k) {
    float h = max(k - abs(a - b), 0.0) / max(k, 0.000001);
    return min(a, b) - h * h * h * k / 6.0;
}

vec2 opRepeat(vec2 p, vec2 period) {
    return mod(p + 0.5 * period, period) - 0.5 * period;
}

vec3 opRepeat(vec3 p, vec3 period) {
    return mod(p + 0.5 * period, period) - 0.5 * period;
}

vec2 opRepeatLimited(vec2 p, vec2 period, vec2 count) {
    return p - period * clamp(floor(p / period + 0.5), -count, count);
}

mat2 rot2(float a) {
    float s = sin(a);
    float c = cos(a);
    return mat2(c, s, -s, c);
}

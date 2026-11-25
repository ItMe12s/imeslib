float hash11(float p) {
    float a = fract(p * 0.6180339887 + 0.2718281);
    float d = a * (a + 23.47) + 13.7 * a;
    return fract(d * (d * 0.0731 + 7.19));
}

float hash12(vec2 p) {
    float a = fract(p.x * 0.3183099 + 0.7071068);
    float b = fract(p.y * 0.3678794 + 0.5772157);
    float d = a * (a + 19.19) + b * (b + 27.37) + 13.7 * a * b;
    return fract(d * (d * 0.0731 + 7.19));
}

float hash13(vec3 p) {
    float a = fract(p.x * 0.3183099 + 0.7071068);
    float b = fract(p.y * 0.3678794 + 0.5772157);
    float c = fract(p.z * 0.4142136 + 0.2360680);
    float d = a * (a + 19.19) + b * (b + 27.37) + c * (c + 11.71) + 13.7 * (a * b + b * c + c * a);
    return fract(d * (d * 0.0731 + 7.19));
}

vec2 hash22(vec2 p) {
    return vec2(hash12(p), hash12(p + vec2(41.3, 17.9)));
}

vec3 hash33(vec3 p) {
    return vec3(hash13(p), hash13(p + vec3(41.3, 17.9, 29.1)), hash13(p + vec3(7.7, 53.1, 31.3)));
}

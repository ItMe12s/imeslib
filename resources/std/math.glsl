const float PI = 3.14159265359;
const float TAU = 6.28318530718;
const float GOLDEN_ANGLE = 2.39996322973;
const float SQRT1_2 = 0.70710678119;
const float SQRT3 = 1.73205080757;
const vec3 LUMA = vec3(0.2126, 0.7152, 0.0722);
const float QUANT = 1.0 / 255.0;
const float REF_FPS = 60.0;

float perFrame(float k) {
    return pow(max(k, 0.0001), u_delta * REF_FPS);
}

uniform sampler2D lut;
uniform vec4 lut_rect;

const float CURVE_SIZE = 256.0;
const float CURVE_ROWS = 4.0;

vec4 curveTap(float x, float row) {
    float u = x * ((CURVE_SIZE - 1.0) / CURVE_SIZE) + 0.5 / CURVE_SIZE;
    float v = 1.0 - (row + 0.5) / CURVE_ROWS;
    return texture2D(lut, lut_rect.xy + vec2(u, v) * lut_rect.zw);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec3 c = clamp(scene.rgb, 0.0, 1.0);
    vec3 r = vec3(curveTap(c.r, 1.0).r, curveTap(c.g, 2.0).g, curveTap(c.b, 3.0).b);
    return vec4(curveTap(r.r, 0.0).r, curveTap(r.g, 0.0).g, curveTap(r.b, 0.0).b, scene.a);
}

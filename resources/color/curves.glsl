uniform sampler2D lut;
uniform vec4 lut_rect;

vec3 curveRow(vec3 c, float row) {
    vec3 u = c * (255.0 / 256.0) + 0.5 / 256.0;
    float v = 1.0 - (row + 0.5) / 4.0;
    vec2 o = lut_rect.xy;
    vec2 s = lut_rect.zw;
    return vec3(
        texture2D(lut, o + vec2(u.r, v) * s).r,
        texture2D(lut, o + vec2(u.g, v) * s).g,
        texture2D(lut, o + vec2(u.b, v) * s).b
    );
}

vec4 effect(vec4 scene, vec2 uv) {
    vec3 c = clamp(scene.rgb, 0.0, 1.0);
    vec3 r = vec3(curveRow(c, 1.0).r, curveRow(c, 2.0).g, curveRow(c, 3.0).b);
    return vec4(curveRow(r, 0.0), scene.a);
}

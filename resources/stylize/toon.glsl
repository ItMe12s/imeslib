uniform float bands;
uniform float softness;
uniform float outline;
uniform vec4 outlinecolor;
uniform float threshold;
uniform float width;

float lumaOf(vec4 c) {
    return dot(c.rgb, vec3(0.2126, 0.7152, 0.0722));
}

vec4 effect(vec4 scene, vec2 uv) {
    float steps = max(bands, 2.0);
    float y = clamp(lumaOf(scene), 0.0, 1.0);
    float x = y * (steps - 0.001);
    float edge = max(softness, 0.001);
    float level = (floor(x) + smoothstep(1.0 - edge, 1.0, fract(x))) / (steps - 1.0);
    level = 0.1 + 0.9 * min(level, 1.0);
    vec3 c = scene.rgb * (level / max(y, 0.001));
    c = clamp(c, 0.0, 1.0);

    vec2 o = u_sceneTexel * width * u_px;
    float gx = lumaOf(sceneAt(uv + vec2(o.x, 0.0))) - lumaOf(sceneAt(uv - vec2(o.x, 0.0)));
    float gy = lumaOf(sceneAt(uv + vec2(0.0, o.y))) - lumaOf(sceneAt(uv - vec2(0.0, o.y)));
    float line = smoothstep(threshold, threshold * 2.0 + 0.001, length(vec2(gx, gy))) * outline;
    c = mix(c, outlinecolor.rgb, line * outlinecolor.a);
    return vec4(c, scene.a);
}

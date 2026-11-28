uniform int mode;
uniform float threshold;
uniform float width;
uniform vec4 color;
uniform vec4 background;
uniform bool invert;

float lumaAt(vec2 p) {
    return dot(texture2D(u_scene, p).rgb, vec3(0.2126, 0.7152, 0.0722));
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 o = u_sceneTexel * width * u_px;
    float tl = lumaAt(uv + vec2(-o.x, o.y));
    float t = lumaAt(uv + vec2(0.0, o.y));
    float tr = lumaAt(uv + o);
    float le = lumaAt(uv + vec2(-o.x, 0.0));
    float c = lumaAt(uv);
    float ri = lumaAt(uv + vec2(o.x, 0.0));
    float bl = lumaAt(uv - o);
    float b = lumaAt(uv + vec2(0.0, -o.y));
    float br = lumaAt(uv + vec2(o.x, -o.y));
    float mag;
    if (mode == 1) {
        mag = length(vec2(c - br, ri - b));
    }
    else if (mode == 2) {
        mag = abs(8.0 * c - (tl + t + tr + le + ri + bl + b + br)) * 0.5;
    }
    else {
        float gx = (tr + 2.0 * ri + br) - (tl + 2.0 * le + bl);
        float gy = (tl + 2.0 * t + tr) - (bl + 2.0 * b + br);
        mag = length(vec2(gx, gy)) * 0.25;
    }
    float m = smoothstep(threshold, threshold + 0.15, mag);
    if (invert) m = 1.0 - m;
    vec3 base = mix(scene.rgb, background.rgb, background.a);
    return vec4(mix(base, color.rgb, m * color.a), scene.a);
}

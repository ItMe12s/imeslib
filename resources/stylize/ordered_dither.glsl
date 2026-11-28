uniform sampler2D noise;
uniform vec4 noise_rect;
uniform int mode;
uniform float levels;
uniform float scale;
uniform int count;
uniform float spread;
uniform vec4 palette[8];
uniform float amount;

float bayerLevel(vec2 p) {
    vec2 q = mod(floor(p), 2.0);
    return 2.0 * q.x + 3.0 * q.y - 4.0 * q.x * q.y;
}

float threshold(vec2 p) {
    if (mode == 0) return (bayerLevel(p) + 0.5) / 4.0;
    if (mode == 1) return (4.0 * bayerLevel(p) + bayerLevel(p / 2.0) + 0.5) / 16.0;
    if (mode == 2) {
        return (16.0 * bayerLevel(p) + 4.0 * bayerLevel(p / 2.0) + bayerLevel(p / 4.0) + 0.5) / 64.0;
    }
    if (mode == 3) {
        vec2 t = (mod(floor(p), 64.0) + 0.5) / 64.0;
        return texture2D(noise, noise_rect.xy + t * noise_rect.zw).r;
    }
    return fract(52.9829189 * fract(dot(floor(p), vec2(0.06711056, 0.00583715))));
}

vec3 nearest(vec3 c) {
    vec3 best = palette[0].rgb;
    float bestD = 1000.0;
    for (int i = 0; i < 8; i++) {
        if (i >= count) break;
        vec3 d = c - palette[i].rgb;
        float dist = dot(d, d);
        if (dist < bestD) {
            bestD = dist;
            best = palette[i].rgb;
        }
    }
    return best;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 p = uv * u_resolution / max(scale, 1.0) * u_px;
    float t = threshold(p);
    vec3 result;
    if (count > 0) {
        result = nearest(clamp(scene.rgb + (t - 0.5) * spread, 0.0, 1.0));
    }
    else {
        float steps = max(levels, 2.0) - 1.0;
        result = clamp(floor(scene.rgb * steps + t) / steps, 0.0, 1.0);
    }
    return vec4(mix(scene.rgb, result, amount), scene.a);
}

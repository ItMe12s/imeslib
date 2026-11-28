uniform int mode;
uniform vec4 color1;
uniform vec4 color2;
uniform vec4 color3;
uniform vec4 color4;
uniform vec4 stops;
uniform float angle;
uniform float scale;
uniform bool repeat;
uniform bool dither;
uniform float amount;

vec4 stopMix(vec4 c, vec4 next, float a, float b, float t) {
    return mix(c, next, clamp((t - a) / max(b - a, 0.0001), 0.0, 1.0));
}

vec4 effect(vec4 scene, vec2 uv) {
    float aspect = u_resolution.x / u_resolution.y;
    vec2 p = (uv - u_anchor) * vec2(aspect, 1.0);
    float a = radians(angle);
    vec2 dir = vec2(cos(a), sin(a));
    float t;
    if (mode == 0) t = dot(p, dir) / (abs(dir.x) * aspect + abs(dir.y)) + 0.5;
    else if (mode == 1) t = length(p) * 2.0;
    else if (mode == 2) t = fract((atan(p.y, p.x) - a) / 6.28318530718);
    else t = (abs(p.x) + abs(p.y)) * 2.0;
    t *= scale;
    if (repeat) t = 1.0 - abs(mod(t, 2.0) - 1.0);
    t = clamp(t, 0.0, 1.0);
    vec4 c = stopMix(color1, color2, stops.x, stops.y, t);
    c = stopMix(c, color3, stops.y, stops.z, t);
    c = stopMix(c, color4, stops.z, stops.w, t);
    if (dither) {
        vec2 px = uv * u_resolution;
        c.rgb += (fract(52.9829189 * fract(dot(px, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0;
    }
    return vec4(mix(scene.rgb, c.rgb, c.a * clamp(amount, 0.0, 1.0)), scene.a);
}

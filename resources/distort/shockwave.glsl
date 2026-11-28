uniform float progress;
uniform float radius;
uniform float width;
uniform float strength;
uniform float ring;
uniform vec4 ringcolor;
uniform float chroma;

const float PUSH_GAIN = 4.0;
const float RING_FALLOFF = 8.0;
const float FADE_IN = 0.03;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 p = (uv - u_anchor) * asp;
    float d = length(p);
    float pxs = u_px / u_resolution.y;
    float t = (d - radius * pxs * progress) / max(width * pxs, 0.0001);
    float s = clamp(t, -1.0, 1.0);
    float fade = (1.0 - progress) * smoothstep(0.0, FADE_IN, progress);
    vec2 dir = p / max(d, 0.0001);
    vec2 q = uv - dir * (strength * pxs * PUSH_GAIN * s * (1.0 - abs(s)) * fade) / asp;
    vec4 col;
    if (chroma > 0.0) {
        vec2 c = dir * (chroma * pxs * (1.0 - abs(s)) * fade) / asp;
        vec4 tr = texture2D(u_scene, q + c);
        vec4 tg = texture2D(u_scene, q);
        vec4 tb = texture2D(u_scene, q - c);
        col = straightAlpha(vec4(tr.r, tg.g, tb.b, tg.a));
    }
    else {
        col = straightAlpha(texture2D(u_scene, q));
    }
    float ink = ring * ringcolor.a * exp(-t * t * RING_FALLOFF) * fade;
    return vec4(mix(col.rgb, ringcolor.rgb, ink), max(col.a, ink));
}

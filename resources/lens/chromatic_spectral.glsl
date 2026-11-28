uniform float strength;
uniform float falloff;
uniform int direction;
uniform float angle;

const int TAPS = 8;
const float RED_START = 0.2;
const float BLUE_END = 0.8;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 d = (uv - u_anchor) * u_resolution;
    float len = length(d);
    float t = len / (0.5 * length(u_resolution));
    vec2 dir = d / max(len, 0.0001);
    if (direction != 0) dir = vec2(cos(radians(angle)), sin(radians(angle)));
    vec2 off = dir * strength * u_px * pow(t, max(falloff, 0.0001)) * u_sceneTexel;
    vec3 sum = vec3(0.0);
    vec3 wsum = vec3(0.0);
    float alpha = 0.0;
    for (int i = 0; i < TAPS; i++) {
        float s = float(i) / float(TAPS - 1);
        float c = abs(2.0 * s - 1.0);
        vec3 w = vec3(smoothstep(RED_START, 1.0, s), 1.0 - c * c, 1.0 - smoothstep(0.0, BLUE_END, s));
        vec4 tap = texture2D(u_scene, uv + off * (2.0 * s - 1.0));
        sum += tap.rgb * w;
        wsum += w;
        alpha += tap.a;
    }
    return straightAlpha(vec4(sum / wsum, alpha / float(TAPS)));
}

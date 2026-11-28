uniform vec4 from[6];
uniform vec4 to[6];
uniform int count;
uniform float tolerance;

vec4 material(vec4 src, vec2 uv, vec2 local) {
    vec3 c = src.rgb / max(src.a, 0.0001);
    vec3 target = c;
    float best = 0.0;
    for (int i = 0; i < 6; i++) {
        if (i >= count) break;
        float d = distance(c, from[i].rgb);
        float w = 1.0 - smoothstep(tolerance * 0.5, tolerance, d);
        if (w > best) {
            best = w;
            target = to[i].rgb;
        }
    }
    return vec4(mix(c, target, best) * src.a, src.a);
}

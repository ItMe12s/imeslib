uniform sampler2D u_start;
uniform float iteration;
uniform float axis;
uniform float angle;
uniform float stride;
uniform float attenuation;

vec3 tap(vec2 uv, vec2 offset) {
    if (iteration < 0.5) return texture2D(u_start, uv + offset).rgb;
    return texture2D(u_scene, uv + offset).rgb;
}

vec4 effect(vec4 scene, vec2 uv) {
    float a = radians(axis + angle);
    float spacing = stride * pow(4.0, iteration);
    vec2 dir = vec2(cos(a), sin(a)) * spacing * u_sceneTexel;
    float decay = pow(attenuation, pow(4.0, iteration));
    vec3 sum = tap(uv, vec2(0.0));
    float total = 1.0;
    float w = 1.0;
    for (int j = 1; j < 4; j++) {
        w *= decay;
        vec2 o = dir * float(j);
        sum += (tap(uv, o) + tap(uv, -o)) * w;
        total += 2.0 * w;
    }
    return vec4(sum / total, 1.0);
}

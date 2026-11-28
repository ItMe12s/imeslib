uniform float dispersal;
uniform float halo;
uniform float distortion;

vec3 fetch(vec2 uv, vec2 dir) {
    return vec3(
        texture2D(u_scene, uv - dir).r, texture2D(u_scene, uv).g, texture2D(u_scene, uv + dir).b
    );
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 aspect = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 flipped = vec2(1.0) - uv;
    vec2 toCenter = vec2(0.5) - flipped;
    vec2 dir = normalize(toCenter * aspect + vec2(0.0001)) / aspect * distortion;
    vec2 stepv = toCenter * dispersal;
    vec3 sum = vec3(0.0);
    for (int i = 0; i < 5; i++) {
        vec2 p = fract(flipped + stepv * float(i));
        float w = 1.0 - length(vec2(0.5) - p) * 1.41421356;
        sum += fetch(p, dir) * pow(max(w, 0.0), 10.0);
    }
    vec2 ring = normalize(toCenter * aspect + vec2(0.0001)) / aspect * halo;
    vec2 q = fract(flipped + ring);
    float wr = 1.0 - length(vec2(0.5) - q) * 1.41421356;
    sum += fetch(q, dir) * pow(max(wr, 0.0), 5.0);
    return vec4(sum, 1.0);
}

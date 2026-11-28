uniform sampler2D map;
uniform vec4 map_rect;
uniform float strength;
uniform vec2 channels;
uniform vec2 speed;

float pick(vec3 m, float i) {
    return i < 0.5 ? m.r : (i < 1.5 ? m.g : m.b);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 asp = vec2(u_resolution.x / u_resolution.y, 1.0);
    vec2 mp = fract(uv + speed * u_time);
    vec4 m = texture2D(map, map_rect.xy + mp * map_rect.zw);
    vec2 d = (vec2(pick(m.rgb, channels.x), pick(m.rgb, channels.y)) - 0.5) * 2.0 * m.a;
    return sceneAt(uv + d * strength * u_px / u_resolution.y / asp);
}

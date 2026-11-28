uniform float minzoom;
uniform vec4 color;

vec4 effect(vec4 scene, vec2 uv) {
    float z = max(u_zoom, 0.0001);
    vec2 g = abs(fract(uv * u_resolution + 0.5) - 0.5);
    float w = 0.5 / z;
    float line = 1.0 - smoothstep(w - 0.5 / z, w + 0.5 / z, min(g.x, g.y));
    float fade = smoothstep(minzoom, minzoom * 2.0, z);
    return vec4(mix(scene.rgb, color.rgb, line * color.a * fade), scene.a);
}

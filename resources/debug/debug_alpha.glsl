uniform float size;
uniform vec4 color1;
uniform vec4 color2;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 cell = floor(uv * u_resolution / max(size * u_px, 1.0));
    vec3 bg = mod(cell.x + cell.y, 2.0) < 0.5 ? color1.rgb : color2.rgb;
    return vec4(mix(bg, scene.rgb, scene.a), 1.0);
}

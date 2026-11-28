uniform vec4 red;
uniform vec4 green;
uniform vec4 blue;
uniform bool monochrome;

vec4 effect(vec4 scene, vec2 uv) {
    vec3 c = scene.rgb;
    float r = dot(c, red.xyz) + red.w;
    if (monochrome) return vec4(vec3(r), scene.a);
    return vec4(r, dot(c, green.xyz) + green.w, dot(c, blue.xyz) + blue.w, scene.a);
}

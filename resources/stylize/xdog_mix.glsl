uniform sampler2D u_g1;
uniform float tau;
uniform float eps;
uniform float phi;
uniform vec4 ink;
uniform vec4 paper;
uniform float amount;

float tanhSoft(float x) {
    float e = exp(2.0 * clamp(x, -10.0, 10.0));
    return (e - 1.0) / (e + 1.0);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 base = straightAlpha(texture2D(u_input, uv));
    float g1 = dot(straightAlpha(texture2D(u_g1, uv)).rgb, vec3(0.2126, 0.7152, 0.0722));
    float g2 = dot(scene.rgb, vec3(0.2126, 0.7152, 0.0722));
    float d = g1 - tau * g2;
    float t = clamp(0.5 * (1.0 + tanhSoft(phi * (d - eps))), 0.0, 1.0);
    vec3 rgb = mix(ink.rgb, paper.rgb, t);
    return vec4(mix(base.rgb, rgb, amount), base.a);
}

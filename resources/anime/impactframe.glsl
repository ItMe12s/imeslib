uniform float threshold;
uniform float fps;
uniform float hold;
uniform float amount;
uniform float accent;
uniform vec4 accentcolor;
uniform float ink;
uniform bool flip;

float lumaAt(vec2 uv) {
    return dot(sceneAt(uv).rgb, vec3(0.299, 0.587, 0.114));
}

vec4 effect(vec4 scene, vec2 uv) {
    float l = dot(scene.rgb, vec3(0.299, 0.587, 0.114));
    float f = floor(u_time * max(fps, 0.0001));
    float inv = flip ? mod(f, 2.0) : 0.0;
    float tone = abs(step(threshold, l) - inv);
    vec2 o = u_sceneTexel;
    float gx = lumaAt(uv + vec2(o.x, 0.0)) - lumaAt(uv - vec2(o.x, 0.0));
    float gy = lumaAt(uv + vec2(0.0, o.y)) - lumaAt(uv - vec2(0.0, o.y));
    float edge = smoothstep(0.15, 0.45, length(vec2(gx, gy)));
    vec3 rgb = vec3(tone);
    rgb = mix(rgb, vec3(inv), edge * ink);
    float red = step(accent, scene.r - max(scene.g, scene.b));
    rgb = mix(rgb, accentcolor.rgb, red * accentcolor.a);
    rgb = mix(rgb, prevAt(uv).rgb, hold);
    return vec4(mix(scene.rgb, rgb, amount), scene.a);
}

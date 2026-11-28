#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float direction;
uniform int layers;
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = uv * u_resolution / u_resolution.y * density;
    float aa = density / u_resolution.y;
    float sz = min(size * density / 1080.0, 0.16);
    float ang = radians(direction);
    vec2 dir = vec2(cos(ang), sin(ang));
    vec2 side = vec2(-dir.y, dir.x);
    vec3 rgb = scene.rgb;
    for (int i = 0; i < 3; i++) {
        if (i >= layers) break;
        float k = 1.0 + 0.7 * float(i);
        vec2 q = base * k + float(i) * vec2(11.3, 5.7);
        vec2 id = floor(q);
        vec2 h = hash22(id);
        float h3 = hash12(id + vec2(3.1, 8.7));
        float life = fract(u_time * speed * 0.1 * (0.7 + 0.6 * h.y) + hash12(id + vec2(17.3, 5.9)));
        vec2 c = vec2(0.5) + (h - 0.5) * 0.3 + dir * (life - 0.5) * 0.3 + side * 0.06 * sin(life * 10.0 + h.x * 6.28318530718);
        vec2 f = rot2(h3 * 6.28318530718 + 0.8 * sin(life * 8.0 + h.x * 6.28318530718)) * (fract(q) - c);
        float flutter = 0.45 + 0.55 * abs(cos(life * 7.0 + h.y * 6.28318530718));
        float d = sdEllipse(f, vec2(sz, sz * 0.55 * flutter));
        float alive = smoothstep(0.0, 0.1, life) * (1.0 - smoothstep(0.9, 1.0, life)) * (1.0 - 0.3 * float(i));
        vec3 c3 = color.rgb * (0.85 + 0.3 * h3);
        c3 = mix(c3, vec3(1.0), 0.25 * (1.0 - smoothstep(-0.5 * sz, 0.0, d)));
        rgb = mix(rgb, c3, fill(d, aa * k) * alive * color.a * amount);
    }
    return vec4(rgb, scene.a);
}

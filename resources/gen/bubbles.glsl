#include "imes.imeslib/gen_common.glsl"
#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float direction;
uniform int layers;
uniform vec4 color;
uniform float amount;

const float MAX_SIZE = 0.17;
const float TIME_SCALE = 0.12;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = layerBase(uv, density);
    float aa = layerAA(density);
    float sz = spriteSize(size, density, MAX_SIZE);
    float ang = radians(direction);
    vec2 dir = vec2(cos(ang), sin(ang));
    vec2 side = vec2(-dir.y, dir.x);
    vec3 rgb = scene.rgb;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (i >= layers) break;
        float k;
        vec2 q = layerCoord(base, i, k);
        vec2 id = floor(q);
        vec2 h = hash22(id);
        float life =
            fract(u_time * speed * TIME_SCALE * (0.7 + 0.6 * h.y) + hash12(id + vec2(17.3, 5.9)));
        vec2 c = vec2(0.5) + (h - 0.5) * 0.2 + dir * (life - 0.5) * 0.4 +
            side * 0.06 * sin(life * 12.0 + h.x * TAU);
        float r = sz * (0.6 + 0.4 * h.x);
        vec2 f = fract(q) - c;
        float d = length(f) - r;
        float alive =
            smoothstep(0.0, 0.15, life) * (1.0 - smoothstep(0.85, 1.0, life)) * layerFade(i);
        float rk = aa * k;
        float ring = stroke(d, max(0.16 * r, rk), rk);
        float body = fill(d, rk) * 0.12;
        float hl = fill(length(f - r * vec2(-0.35, 0.35)) - 0.2 * r, rk);
        rgb = mix(rgb, color.rgb, min(ring * 0.8 + body, 1.0) * alive * color.a * amount);
        rgb += vec3(hl * 0.6 * alive * amount);
    }
    return vec4(rgb, scene.a);
}

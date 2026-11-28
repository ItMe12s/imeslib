#include "imes.imeslib/color.glsl"
#include "imes.imeslib/gen_common.glsl"
#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform float direction;
uniform int layers;
uniform vec4 color;
uniform float amount;

const float MAX_SIZE = 0.16;
const float TIME_SCALE = 0.15;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = layerBase(uv, density);
    float aa = layerAA(density);
    float sz = spriteSize(size, density, MAX_SIZE);
    float ang = radians(direction);
    vec2 dir = vec2(cos(ang), sin(ang));
    vec3 rgb = scene.rgb;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (i >= layers) break;
        float k;
        vec2 q = layerCoord(base, i, k);
        vec2 id = floor(q);
        vec2 h = hash22(id);
        float h3 = hash12(id + vec2(3.1, 8.7));
        float life =
            fract(u_time * speed * TIME_SCALE * (0.7 + 0.6 * h.y) + hash12(id + vec2(17.3, 5.9)));
        vec2 c = vec2(0.5) + (h - 0.5) * 0.3 + dir * (life - 0.5) * 0.3;
        vec2 f = rot2(h3 * TAU + life * (4.0 + 6.0 * h.x)) * (fract(q) - c);
        float flutter = 0.25 + 0.75 * abs(cos(life * 9.0 + h.y * TAU));
        float d = sdBox(f, vec2(sz, sz * 0.5 * flutter));
        float alive = smoothstep(0.0, 0.1, life) * (1.0 - smoothstep(0.9, 1.0, life)) * layerFade(i);
        vec3 c3 = hsv2rgb(vec3(hash12(id + vec2(5.5, 1.1)), 0.75, 1.0)) * color.rgb *
            (0.7 + 0.3 * flutter);
        rgb = mix(rgb, c3, fill(d, aa * k) * alive * color.a * amount);
    }
    return vec4(rgb, scene.a);
}

#include "imes.imeslib/gen_common.glsl"
#include "imes.imeslib/particle.glsl"

uniform float density;
uniform float size;
uniform float speed;
uniform int layers;
uniform vec4 color;
uniform float amount;

const float MAX_SIZE = 0.18;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 base = layerBase(uv, density);
    float sz = spriteSize(size, density, MAX_SIZE);
    float m = 0.0;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (i >= layers) break;
        float k;
        vec2 q = layerCoord(base, i, k);
        vec2 id = floor(q);
        vec2 h = hash22(id);
        float tw = pow(max(0.0, sin(u_time * speed * (1.0 + 2.0 * h.y) + h.x * TAU)), 6.0);
        vec2 f = abs(fract(q) - (0.5 + (h - 0.5) * 0.6)) / max(sz * tw, 0.0001);
        float s = sqrt(f.x) + sqrt(f.y);
        m += (1.0 - smoothstep(0.6, 1.0, s)) * tw * layerFade(i);
    }
    return vec4(scene.rgb + color.rgb * color.a * min(m, 1.0) * amount, scene.a);
}

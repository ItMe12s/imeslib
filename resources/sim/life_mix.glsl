#include "imes.imeslib/simlib.glsl"

uniform vec4 alivecolor;
uniform vec4 deadcolor;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 c = (floor(uv / u_sceneTexel) + 0.5) * u_sceneTexel;
    float v = texture2D(u_scene, c).g;
    vec4 cp = mix(vec4(deadcolor.rgb * deadcolor.a, deadcolor.a),
        vec4(alivecolor.rgb * alivecolor.a, alivecolor.a), v);
    vec4 base = straightAlpha(texture2D(u_input, uv));
    return simOver(base, cp.rgb / max(cp.a, 0.0001), cp.a * amount);
}

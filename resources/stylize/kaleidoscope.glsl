#include "imes.imeslib/math.glsl"

uniform float segments;
uniform float angle;
uniform float zoom;

vec4 effect(vec4 scene, vec2 uv) {
    float aspect = u_resolution.x / u_resolution.y;
    vec2 p = (uv - u_anchor) * vec2(aspect, 1.0);
    float seg = TAU / max(floor(segments + 0.5), 1.0);
    float a = mod(atan(p.y, p.x), seg);
    a = abs(a - 0.5 * seg) + radians(angle);
    vec2 q = length(p) / zoom * vec2(cos(a), sin(a));
    return sceneAt(u_anchor + q / vec2(aspect, 1.0));
}

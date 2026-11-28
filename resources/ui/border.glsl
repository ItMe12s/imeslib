#include "imes.imeslib/ui_common.glsl"

uniform float width;
uniform vec4 color1;
uniform vec4 color2;
uniform float angle;
uniform float speed;
uniform float radius;
uniform float inset;

vec4 effect(vec4 scene, vec2 uv) {
    float d = uiBoxDist(uv, inset, radius);
    float ring = fill(d, 1.0) * (1.0 - fill(d + width * u_px, 1.0));
    float a = radians(angle + speed * 360.0 * u_time);
    vec2 dir = vec2(cos(a), sin(a));
    vec2 hb = uiHalf(inset);
    float t = dot(uiPos(uv), dir) / max(dot(hb, abs(dir)), 1.0) * 0.5 + 0.5;
    vec4 c = mix(color1, color2, clamp(t, 0.0, 1.0));
    return uiOver(vec4(c.rgb, c.a * ring), scene);
}

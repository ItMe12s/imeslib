#include "imes.imeslib/math.glsl"

const float CORNER_SCALE = 1.0 / SQRT1_2;

vec3 tent3(vec2 uv, vec2 texel) {
    vec3 sum = texture2D(u_scene, uv).rgb * 0.25;
    sum += (texture2D(u_scene, uv + vec2(-texel.x, 0.0)).rgb +
            texture2D(u_scene, uv + vec2(texel.x, 0.0)).rgb +
            texture2D(u_scene, uv + vec2(0.0, -texel.y)).rgb +
            texture2D(u_scene, uv + vec2(0.0, texel.y)).rgb) *
        0.125;
    sum +=
        (texture2D(u_scene, uv - texel).rgb + texture2D(u_scene, uv + vec2(texel.x, -texel.y)).rgb +
         texture2D(u_scene, uv + vec2(-texel.x, texel.y)).rgb + texture2D(u_scene, uv + texel).rgb) *
        0.0625;
    return sum;
}

float glowAlpha(float baseAlpha, vec3 glow) {
    return max(baseAlpha, min(max(glow.r, max(glow.g, glow.b)), 1.0));
}

vec4 addGlow(vec4 base, vec3 glow) {
    float a = glowAlpha(base.a, glow);
    return vec4((base.rgb * base.a + glow) / max(a, 0.0001), a);
}

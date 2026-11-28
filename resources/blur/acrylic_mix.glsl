#include "imes.imeslib/dither.glsl"

uniform sampler2D u_blur;
uniform vec4 tint;
uniform float noise;
uniform float saturation;
uniform float brightness;

vec4 effect(vec4 scene, vec2 uv) {
    vec4 blur = straightAlpha(texture2D(u_blur, uv));
    float luma = dot(blur.rgb, vec3(0.299, 0.587, 0.114));
    vec3 rgb = mix(vec3(luma), blur.rgb, saturation) * brightness;
    rgb = mix(rgb, tint.rgb, tint.a);
    rgb += (ign(uv * u_resolution) - 0.5) * noise;
    return vec4(clamp(rgb, 0.0, 1.0), blur.a);
}

/*
Liquid glass refraction, adapted from LiquidGlass by Sepehr Kalanaki.
https://github.com/OverShifted/LiquidGlass/blob/3797fa541c1f026c521a75885ee271f03bdf9f0f/assets/shaders/BatchRenderer2D.glsl

MIT License, Copyright (c) 2026 Sepehr Kalanaki
Permission is hereby granted, free of charge, to any person obtaining a copy of this software
and associated documentation files (the "Software"), to deal in the Software without
restriction, including without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following conditions:
The above copyright notice and this permission notice shall be included in all copies or
substantial portions of the Software.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/

#include "imes.imeslib/dither.glsl"
#include "imes.imeslib/ui_common.glsl"

uniform sampler2D u_blur;
uniform float power;
uniform float refraction;
uniform float noise;
uniform float glow;
uniform float inset;

// bend(x) = 1 - 2.3 * (5.2e)^(-6.9x - 0.7), folded to 1 - BEND_SCALE * exp(BEND_RATE * x)
const float BEND_SCALE = 0.3601798;
const float BEND_RATE = -18.2757445;
const float GLOW_EDGE0 = 0.5;
const float GLOW_EDGE1 = -0.5;
// vec2(-sin(0.5), cos(0.5)), sin(atan(y, x) - 0.5) as a dot with the unit direction
const vec2 GLOW_DIR = vec2(-0.4794255, 0.8775826);
const float MIN_POWER = 1.001;
const float MIN_COORD = 0.0001;
const float MAX_COORD = 2.0;

float lgSuperellipse(vec2 p, float n) {
    vec2 a = clamp(abs(p), MIN_COORD, MAX_COORD);
    vec2 an = exp2(n * log2(a));
    vec2 g = an / a;
    return (an.x + an.y - 1.0) / (n * sqrt(dot(g, g)) + 0.00001);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 base = straightAlpha(texture2D(u_input, uv));
    vec2 hb = max(uiHalf(inset), vec2(1.0));
    vec2 p = uiPos(uv) / hb;
    float d = lgSuperellipse(p, max(power, MIN_POWER));
    float mask = fill(d * min(hb.x, hb.y), 1.0);
    if (mask <= 0.0) {
        return base;
    }
    float dist = max(-d, 0.0);
    float bend = max(1.0 - BEND_SCALE * exp(BEND_RATE * dist), MIN_COORD);
    vec2 suv = clamp(0.5 + p * (exp2(refraction * log2(bend)) * hb / u_resolution), 0.0, 1.0);
    vec4 c = straightAlpha(texture2D(u_blur, suv));
    float g = dot(p, GLOW_DIR) * inversesqrt(max(dot(p, p), 0.00000001));
    g = g * glow * smoothstep(GLOW_EDGE0, GLOW_EDGE1, dist) + 1.0;
    c.rgb = clamp((c.rgb + (ign(uv * u_resolution) - 0.5) * noise) * g, 0.0, 1.0);
    return mix(base, c, mask);
}

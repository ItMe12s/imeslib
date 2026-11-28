/*
 * CRT effect derived from Mattias Gustavsson's crtview/crtemu_pc.h.
 * https://github.com/mattiasgustavsson/crtview/blob/6b996d780265269108b6dcd697c224746cacb8af/source/crtemu_pc.h
 *
 * Copyright (c) 2016 Mattias Gustavsson
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

uniform float curvature;
uniform float scanlines;
uniform float mask;
uniform float aberration;
uniform float vignette;
uniform float brightness;

vec4 effect(vec4 scene, vec2 uv) {
    vec2 c = uv * 2.0 - 1.0;
    c *= 1.1;
    float x2 = c.x * c.x;
    float y2 = c.y * c.y;
    c.x *= 1.0 + y2 * 0.04;
    c.y *= 1.0 + x2 * 0.0625;
    vec2 curved = (c * 0.5 + 0.5) * 0.92 + 0.04;
    vec2 cuv = mix(uv, curved, curvature);

    vec2 ab = aberration * vec2(0.000225, 0.000275);
    vec4 tr = texture2D(u_scene, cuv + vec2(ab.x, ab.x));
    vec4 tg = texture2D(u_scene, cuv + vec2(0.0, -ab.y));
    vec4 tb = texture2D(u_scene, cuv + vec2(-0.000375 * aberration, 0.0));
    vec4 s = straightAlpha(vec4(tr.r, tg.g, tb.b, tg.a));

    vec3 col = pow(abs(s.rgb), vec3(2.2)) * 1.25 + 0.02;
    col *= vec3(0.95, 1.05, 0.95);
    vec3 c2 = col * col;
    col = clamp(col * 1.3 + 0.75 * c2 + 1.25 * c2 * c2 * col, 0.0, 10.0);

    float vig = 0.1 + 16.0 * cuv.x * cuv.y * (1.0 - cuv.x) * (1.0 - cuv.y);
    col *= mix(1.0, 1.3 * sqrt(max(vig, 0.0)), vignette);

    float scan = pow(clamp(0.35 + 0.18 * sin(cuv.y * 1296.0), 0.0, 1.0), 0.9);
    col *= mix(1.0, scan, scanlines);
    float refX = uv.x * u_resolution.x / u_px;
    col *= 1.0 - 0.23 * mask * clamp(mod(refX, 3.75) * 0.4, 0.0, 1.0);
    col *= brightness;

    vec3 x = max(col - 0.004, 0.0);
    col = (x * (6.2 * x + 0.5)) / (x * (6.2 * x + 1.7) + 0.06);

    vec2 e = min(cuv, 1.0 - cuv);
    col *= smoothstep(0.0, 0.005, min(e.x, e.y));
    return vec4(col, s.a);
}

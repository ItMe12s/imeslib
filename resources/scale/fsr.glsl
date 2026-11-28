/*
This shader is derived from AMD FidelityFX Super Resolution 1.0 (EASU).
https://github.com/GPUOpen-Effects/FidelityFX-FSR

Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
*/

uniform float strength;

const mediump float fsrEpsilon = 1e-4;
const float FSR_DIR_EPSILON = 1.0 / 32768.0;

mediump float tapLuma(mediump vec3 color) {
    return color.b * 0.5 + (color.r * 0.5 + color.g);
}

void accumulateDirection(
    inout vec2 dir, inout float len, mediump float weight, mediump float lA, mediump float lB,
    mediump float lC, mediump float lD, mediump float lE
) {
    mediump float dc = lD - lC;
    mediump float cb = lC - lB;
    mediump float lenX = max(abs(dc), abs(cb));
    lenX = 1.0 / max(lenX, fsrEpsilon);
    mediump float dirX = lD - lB;
    dir.x += dirX * weight;
    lenX = clamp(abs(dirX) * lenX, 0.0, 1.0);
    lenX *= lenX;
    len += lenX * weight;

    mediump float ec = lE - lC;
    mediump float ca = lC - lA;
    mediump float lenY = max(abs(ec), abs(ca));
    lenY = 1.0 / max(lenY, fsrEpsilon);
    mediump float dirY = lE - lA;
    dir.y += dirY * weight;
    lenY = clamp(abs(dirY) * lenY, 0.0, 1.0);
    lenY *= lenY;
    len += lenY * weight;
}

void accumulateTap(
    inout mediump vec3 color, inout mediump float weight, mediump vec2 offset, mediump vec2 dir,
    mediump vec2 len2, mediump float lob, mediump float clip, mediump vec3 tapColor
) {
    mediump vec2 rotated;
    rotated.x = offset.x * dir.x + offset.y * dir.y;
    rotated.y = offset.x * (-dir.y) + offset.y * dir.x;
    rotated *= len2;
    mediump float d2 = rotated.x * rotated.x + rotated.y * rotated.y;
    d2 = min(d2, clip);
    mediump float wB = 0.4 * d2 - 1.0;
    mediump float wA = lob * d2 - 1.0;
    wB *= wB;
    wA *= wA;
    wB = 1.5625 * wB - 0.5625;
    mediump float w = wB * wA;
    color += tapColor * w;
    weight += w;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 inputSize = 1.0 / u_sceneTexel;
    vec2 pp = uv * inputSize - 0.5;
    vec2 fp = floor(pp);
    pp -= fp;

    vec2 base = (fp + vec2(0.5)) * u_sceneTexel;
    vec2 stepX = vec2(u_sceneTexel.x, 0.0);
    vec2 stepY = vec2(0.0, u_sceneTexel.y);

    mediump vec3 b = texture2D(u_scene, base - stepY).rgb;
    mediump vec3 c = texture2D(u_scene, base + stepX - stepY).rgb;
    mediump vec3 i = texture2D(u_scene, base - stepX + stepY).rgb;
    mediump vec3 j = texture2D(u_scene, base + stepY).rgb;
    mediump vec4 f = texture2D(u_scene, base);
    mediump vec3 e = texture2D(u_scene, base - stepX).rgb;
    mediump vec3 k = texture2D(u_scene, base + stepX + stepY).rgb;
    mediump vec3 l = texture2D(u_scene, base + 2.0 * stepX + stepY).rgb;
    mediump vec3 h = texture2D(u_scene, base + 2.0 * stepX).rgb;
    mediump vec3 g = texture2D(u_scene, base + stepX).rgb;
    mediump vec3 o = texture2D(u_scene, base + stepX + 2.0 * stepY).rgb;
    mediump vec3 n = texture2D(u_scene, base + 2.0 * stepY).rgb;

    mediump float bL = tapLuma(b);
    mediump float cL = tapLuma(c);
    mediump float iL = tapLuma(i);
    mediump float jL = tapLuma(j);
    mediump float fL = tapLuma(f.rgb);
    mediump float eL = tapLuma(e);
    mediump float kL = tapLuma(k);
    mediump float lL = tapLuma(l);
    mediump float hL = tapLuma(h);
    mediump float gL = tapLuma(g);
    mediump float oL = tapLuma(o);
    mediump float nL = tapLuma(n);

    vec2 dir = vec2(0.0);
    float len = 0.0;
    accumulateDirection(dir, len, (1.0 - pp.x) * (1.0 - pp.y), bL, eL, fL, gL, jL);
    accumulateDirection(dir, len, pp.x * (1.0 - pp.y), cL, fL, gL, hL, kL);
    accumulateDirection(dir, len, (1.0 - pp.x) * pp.y, fL, iL, jL, kL, nL);
    accumulateDirection(dir, len, pp.x * pp.y, gL, jL, kL, lL, oL);

    vec2 dir2 = dir * dir;
    float dirR = dir2.x + dir2.y;
    bool zero = dirR < FSR_DIR_EPSILON;
    dirR = zero ? 1.0 : inversesqrt(max(dirR, 1e-10));
    dir.x = zero ? 1.0 : dir.x;
    dir *= vec2(dirR);

    len = len * 0.5;
    len *= len;
    float stretch = (dir.x * dir.x + dir.y * dir.y) / max(max(abs(dir.x), abs(dir.y)), fsrEpsilon);
    vec2 len2 = vec2(1.0 + (stretch - 1.0) * len, 1.0 - 0.5 * len);
    float lob = 0.5 - 0.29 * len;
    float clip = 1.0 / max(lob, fsrEpsilon);

    mediump vec3 min4 = min(min(f.rgb, g), min(j, k));
    mediump vec3 max4 = max(max(f.rgb, g), max(j, k));

    mediump vec3 accumulation = vec3(0.0);
    mediump float weight = 0.0;
    accumulateTap(accumulation, weight, vec2(0.0, -1.0), dir, len2, lob, clip, b);
    accumulateTap(accumulation, weight, vec2(1.0, -1.0), dir, len2, lob, clip, c);
    accumulateTap(accumulation, weight, vec2(-1.0, 1.0), dir, len2, lob, clip, i);
    accumulateTap(accumulation, weight, vec2(0.0, 1.0), dir, len2, lob, clip, j);
    accumulateTap(accumulation, weight, vec2(0.0, 0.0), dir, len2, lob, clip, f.rgb);
    accumulateTap(accumulation, weight, vec2(-1.0, 0.0), dir, len2, lob, clip, e);
    accumulateTap(accumulation, weight, vec2(1.0, 1.0), dir, len2, lob, clip, k);
    accumulateTap(accumulation, weight, vec2(2.0, 1.0), dir, len2, lob, clip, l);
    accumulateTap(accumulation, weight, vec2(2.0, 0.0), dir, len2, lob, clip, h);
    accumulateTap(accumulation, weight, vec2(1.0, 0.0), dir, len2, lob, clip, g);
    accumulateTap(accumulation, weight, vec2(1.0, 2.0), dir, len2, lob, clip, o);
    accumulateTap(accumulation, weight, vec2(0.0, 2.0), dir, len2, lob, clip, n);

    mediump vec3 bilinear = mix(mix(f.rgb, g, pp.x), mix(j, k, pp.x), pp.y);
    mediump vec3 pixel =
        mix(bilinear, min(max4, max(min4, accumulation * (1.0 / weight))), clamp(strength, 0.0, 1.0));
    return vec4(pixel, f.a);
}

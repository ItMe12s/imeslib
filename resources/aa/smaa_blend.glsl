/*
SMAA 1x neighborhood blending, ported from SMAA.hlsl by Jorge Jimenez et al.
https://github.com/iryoku/smaa/blob/71c806a838bdd7d517df19192a20f0c61b3ca29d/SMAA.hlsl

Copyright (C) 2013 Jorge Jimenez (jorge@iryoku.com)
Copyright (C) 2013 Jose I. Echevarria (joseignacioechevarria@gmail.com)
Copyright (C) 2013 Belen Masia (bmasia@unizar.es)
Copyright (C) 2013 Fernando Navarro (fernandn@microsoft.com)
Copyright (C) 2013 Diego Gutierrez (diegog@unizar.es)

Permission is hereby granted, free of charge, to any person obtaining a copy
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to
do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software. As clarification, there
is no requirement that the copyright notice and permission be included in
binary distributions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

vec3 smaaSrgbToLinear(vec3 color) {
    vec3 low = color / 12.92;
    vec3 high = pow((color + vec3(0.055)) / 1.055, vec3(2.4));
    return mix(low, high, step(vec3(0.04045), color));
}

vec3 smaaLinearToSrgb(vec3 color) {
    color = max(color, vec3(0.0));
    vec3 low = color * 12.92;
    vec3 high = 1.055 * pow(color, vec3(1.0 / 2.4)) - vec3(0.055);
    return clamp(mix(low, high, step(vec3(0.0031308), color)), vec3(0.0), vec3(1.0));
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 t = u_sceneTexel;
    vec4 weights;
    float east = texture2D(u_scene, uv + vec2(t.x, 0.0)).a;
    weights.x = u_transparent ? max(2.0 * east - 1.0, 0.0) : east;
    weights.y = texture2D(u_scene, uv + vec2(0.0, t.y)).g;
    weights.wz = texture2D(u_scene, uv).xz;
    if (dot(weights, vec4(1.0)) < 1e-5) return straightAlpha(texture2D(u_input, uv));

    bool horizontal = max(weights.x, weights.z) > max(weights.y, weights.w);
    vec4 blendingOffset = vec4(0.0, weights.y, 0.0, weights.w);
    vec2 blendingWeight = weights.yw;
    if (horizontal) {
        blendingOffset = vec4(weights.x, 0.0, weights.z, 0.0);
        blendingWeight = weights.xz;
    }
    blendingWeight /= dot(blendingWeight, vec2(1.0));

    vec4 blendingCoord = blendingOffset * vec4(t, -t) + uv.xyxy;
    vec4 color0 = texture2D(u_input, blendingCoord.xy);
    vec4 color1 = texture2D(u_input, blendingCoord.zw);
    float alpha = dot(blendingWeight, vec2(color0.a, color1.a));
    vec2 share = u_transparent ? blendingWeight * vec2(color0.a, color1.a) : blendingWeight;
    share /= max(share.x + share.y, 0.0001);
    vec4 s0 = straightAlpha(color0);
    vec4 s1 = straightAlpha(color1);
    vec3 linearColor = share.x * smaaSrgbToLinear(s0.rgb) + share.y * smaaSrgbToLinear(s1.rgb);
    return vec4(smaaLinearToSrgb(linearColor), alpha);
}

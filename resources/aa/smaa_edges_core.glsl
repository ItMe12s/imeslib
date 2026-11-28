/*
SMAA 1x luma edge detection, ported from SMAA.hlsl by Jorge Jimenez et al.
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

#ifndef SMAA_THRESHOLD
    #define SMAA_THRESHOLD 0.1
#endif
#define SMAA_LOCAL_CONTRAST_ADAPTATION_FACTOR 2.0

float smaaLuma(vec2 uv) {
    return dot(texture2D(u_scene, uv).rgb, vec3(0.2126, 0.7152, 0.0722));
}

vec4 smaaEdges(vec2 uv) {
    vec2 t = u_sceneTexel;
    float c = smaaLuma(uv);
    vec4 delta;
    delta.xy = abs(c - vec2(smaaLuma(uv + vec2(-t.x, 0.0)), smaaLuma(uv + vec2(0.0, -t.y))));
    vec2 edges = step(vec2(SMAA_THRESHOLD), delta.xy);
    if (dot(edges, vec2(1.0)) == 0.0) return vec4(0.0, 0.0, 0.0, 1.0);

    delta.zw = abs(c - vec2(smaaLuma(uv + vec2(t.x, 0.0)), smaaLuma(uv + vec2(0.0, t.y))));
    vec2 maxDelta = max(delta.xy, delta.zw);
    delta.zw =
        abs(c - vec2(smaaLuma(uv + vec2(-2.0 * t.x, 0.0)), smaaLuma(uv + vec2(0.0, -2.0 * t.y))));
    maxDelta = max(maxDelta, delta.zw);
    float finalDelta = max(maxDelta.x, maxDelta.y);
    edges *= step(finalDelta, SMAA_LOCAL_CONTRAST_ADAPTATION_FACTOR * delta.xy);
    return vec4(edges, 0.0, 1.0);
}

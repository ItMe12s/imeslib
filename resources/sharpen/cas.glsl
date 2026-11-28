/*
This shader is derived from AMD FidelityFX Contrast Adaptive Sharpening.
https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK

Copyright (C) 2024 Advanced Micro Devices, Inc.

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

uniform float sharpness;

vec3 casLinear(vec2 uv) {
    vec3 c = sceneAt(uv).rgb;
    return c * c;
}

vec4 effect(vec4 scene, vec2 uv) {
    vec3 center = scene.rgb * scene.rgb;
    vec3 north = casLinear(uv + vec2(0.0, u_sceneTexel.y));
    vec3 south = casLinear(uv - vec2(0.0, u_sceneTexel.y));
    vec3 east = casLinear(uv + vec2(u_sceneTexel.x, 0.0));
    vec3 west = casLinear(uv - vec2(u_sceneTexel.x, 0.0));

    vec3 minimum = min(min(north, south), min(min(east, west), center));
    vec3 maximum = max(max(north, south), max(max(east, west), center));
    vec3 amplify = sqrt(
        clamp(min(minimum, vec3(1.0) - maximum) / max(maximum, vec3(1e-5)), vec3(0.0), vec3(1.0))
    );

    float peak = -1.0 / mix(8.0, 5.0, clamp(sharpness, 0.0, 1.0));
    float weight = amplify.g * peak;
    vec3 filtered = ((north + south + east + west) * weight + center) / (1.0 + 4.0 * weight);
    return vec4(sqrt(clamp(filtered, 0.0, 1.0)), scene.a);
}

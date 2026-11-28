/*
SMAA 1x blending weight calculation, ported from SMAA.hlsl by Jorge Jimenez et al.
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

const int SMAA_MAX_SEARCH_STEPS = 16;
const int SMAA_MAX_SEARCH_STEPS_DIAG = 8;
const float SMAA_CORNER_ROUNDING_NORM = 0.25;
const float SMAA_AREATEX_MAX_DISTANCE = 16.0;
const float SMAA_AREATEX_MAX_DISTANCE_DIAG = 20.0;
const vec2 SMAA_AREATEX_PIXEL_SIZE = 1.0 / vec2(160.0, 560.0);
const vec2 SMAA_SEARCHTEX_SIZE = vec2(66.0, 33.0);
const vec2 SMAA_SEARCHTEX_PACKED_SIZE = vec2(64.0, 16.0);
const float SMAA_DIAG_END = 0.9;
const float SMAA_SEARCH_EDGE_MIN = 0.8281;

uniform sampler2D area;
uniform vec4 area_rect;
uniform sampler2D search;
uniform vec4 search_rect;

vec2 smaaRound(vec2 value) {
    return sign(value) * floor(abs(value) + 0.5);
}

vec4 smaaRound(vec4 value) {
    return sign(value) * floor(abs(value) + 0.5);
}

vec4 smaaEdgeAt(vec2 coord, vec2 offset) {
    return texture2D(u_scene, coord + offset * u_sceneTexel);
}

void smaaMovc(bvec2 cond, inout vec2 variable, vec2 value) {
    if (cond.x) variable.x = value.x;
    if (cond.y) variable.y = value.y;
}

vec2 smaaDecodeDiagBilinear(vec2 e) {
    e.r = e.r * abs(5.0 * e.r - 5.0 * 0.75);
    return smaaRound(e);
}

vec4 smaaDecodeDiagBilinear(vec4 e) {
    e.rb = e.rb * abs(5.0 * e.rb - 5.0 * 0.75);
    return smaaRound(e);
}

vec2 smaaSearchDiag1(vec2 texcoord, vec2 dir, out vec2 e) {
    vec4 coord = vec4(texcoord, -1.0, 1.0);
    vec3 t = vec3(u_sceneTexel, 1.0);
    e = vec2(0.0);
    for (int i = 0; i < SMAA_MAX_SEARCH_STEPS_DIAG; ++i) {
        if (!(coord.z < float(SMAA_MAX_SEARCH_STEPS_DIAG - 1) && coord.w > SMAA_DIAG_END)) break;
        coord.xyz = t * vec3(dir, 1.0) + coord.xyz;
        e = texture2D(u_scene, coord.xy).rg;
        coord.w = dot(e, vec2(0.5));
    }
    return coord.zw;
}

vec2 smaaSearchDiag2(vec2 texcoord, vec2 dir, out vec2 e) {
    vec4 coord = vec4(texcoord, -1.0, 1.0);
    coord.x += 0.25 * u_sceneTexel.x;
    vec3 t = vec3(u_sceneTexel, 1.0);
    e = vec2(0.0);
    for (int i = 0; i < SMAA_MAX_SEARCH_STEPS_DIAG; ++i) {
        if (!(coord.z < float(SMAA_MAX_SEARCH_STEPS_DIAG - 1) && coord.w > SMAA_DIAG_END)) break;
        coord.xyz = t * vec3(dir, 1.0) + coord.xyz;
        e = smaaDecodeDiagBilinear(texture2D(u_scene, coord.xy).rg);
        coord.w = dot(e, vec2(0.5));
    }
    return coord.zw;
}

vec2 smaaAreaDiag(vec2 dist, vec2 e) {
    vec2 texcoord = SMAA_AREATEX_MAX_DISTANCE_DIAG * e + dist;
    texcoord = SMAA_AREATEX_PIXEL_SIZE * texcoord + 0.5 * SMAA_AREATEX_PIXEL_SIZE;
    texcoord.x += 0.5;
    return texture2D(area, texcoord * vec2(area_rect.z, -area_rect.w)).rg;
}

vec2 smaaDiagWeights(vec2 texcoord, vec2 e) {
    vec2 t = u_sceneTexel;
    vec2 weights = vec2(0.0);

    vec4 d;
    vec2 end;
    if (e.r > 0.0) {
        d.xz = smaaSearchDiag1(texcoord, vec2(-1.0, 1.0), end);
        d.x += end.y > SMAA_DIAG_END ? 1.0 : 0.0;
    }
    else d.xz = vec2(0.0);
    d.yw = smaaSearchDiag1(texcoord, vec2(1.0, -1.0), end);

    if (d.x + d.y > 2.0) {
        vec4 coords = vec4(-d.x + 0.25, d.x, d.y, -d.y - 0.25) * t.xyxy + texcoord.xyxy;
        vec4 c;
        c.xy = smaaEdgeAt(coords.xy, vec2(-1.0, 0.0)).rg;
        c.zw = smaaEdgeAt(coords.zw, vec2(1.0, 0.0)).rg;
        c.yxwz = smaaDecodeDiagBilinear(c.xyzw);
        vec2 cc = 2.0 * c.xz + c.yw;
        smaaMovc(greaterThanEqual(d.zw, vec2(SMAA_DIAG_END)), cc, vec2(0.0));
        weights += smaaAreaDiag(d.xy, cc);
    }

    d.xz = smaaSearchDiag2(texcoord, vec2(-1.0, -1.0), end);
    if (smaaEdgeAt(texcoord, vec2(1.0, 0.0)).r > 0.0) {
        d.yw = smaaSearchDiag2(texcoord, vec2(1.0, 1.0), end);
        d.y += end.y > SMAA_DIAG_END ? 1.0 : 0.0;
    }
    else d.yw = vec2(0.0);

    if (d.x + d.y > 2.0) {
        vec4 coords = vec4(-d.x, -d.x, d.y, d.y) * t.xyxy + texcoord.xyxy;
        vec4 c;
        c.x = smaaEdgeAt(coords.xy, vec2(-1.0, 0.0)).g;
        c.y = smaaEdgeAt(coords.xy, vec2(0.0, -1.0)).r;
        c.zw = smaaEdgeAt(coords.zw, vec2(1.0, 0.0)).gr;
        vec2 cc = 2.0 * c.xz + c.yw;
        smaaMovc(greaterThanEqual(d.zw, vec2(SMAA_DIAG_END)), cc, vec2(0.0));
        weights += smaaAreaDiag(d.xy, cc).gr;
    }
    return weights;
}

float smaaSearchLength(vec2 e, float offset) {
    vec2 scale = SMAA_SEARCHTEX_SIZE * vec2(0.5, -1.0);
    vec2 bias = SMAA_SEARCHTEX_SIZE * vec2(offset, 1.0);
    scale += vec2(-1.0, 1.0);
    bias += vec2(0.5, -0.5);
    scale *= 1.0 / SMAA_SEARCHTEX_PACKED_SIZE;
    bias *= 1.0 / SMAA_SEARCHTEX_PACKED_SIZE;
    return texture2D(search, (scale * e + bias) * vec2(search_rect.z, -search_rect.w)).r;
}

float smaaSearchXLeft(vec2 texcoord, float end) {
    vec2 e = vec2(0.0, 1.0);
    for (int i = 0; i < SMAA_MAX_SEARCH_STEPS; ++i) {
        if (!(texcoord.x > end && e.g > SMAA_SEARCH_EDGE_MIN && e.r == 0.0)) break;
        e = texture2D(u_scene, texcoord).rg;
        texcoord = -vec2(2.0, 0.0) * u_sceneTexel + texcoord;
    }
    float offset = -(255.0 / 127.0) * smaaSearchLength(e, 0.0) + 3.25;
    return u_sceneTexel.x * offset + texcoord.x;
}

float smaaSearchXRight(vec2 texcoord, float end) {
    vec2 e = vec2(0.0, 1.0);
    for (int i = 0; i < SMAA_MAX_SEARCH_STEPS; ++i) {
        if (!(texcoord.x < end && e.g > SMAA_SEARCH_EDGE_MIN && e.r == 0.0)) break;
        e = texture2D(u_scene, texcoord).rg;
        texcoord = vec2(2.0, 0.0) * u_sceneTexel + texcoord;
    }
    float offset = -(255.0 / 127.0) * smaaSearchLength(e, 0.5) + 3.25;
    return -u_sceneTexel.x * offset + texcoord.x;
}

float smaaSearchYUp(vec2 texcoord, float end) {
    vec2 e = vec2(1.0, 0.0);
    for (int i = 0; i < SMAA_MAX_SEARCH_STEPS; ++i) {
        if (!(texcoord.y > end && e.r > SMAA_SEARCH_EDGE_MIN && e.g == 0.0)) break;
        e = texture2D(u_scene, texcoord).rg;
        texcoord = -vec2(0.0, 2.0) * u_sceneTexel + texcoord;
    }
    float offset = -(255.0 / 127.0) * smaaSearchLength(e.gr, 0.0) + 3.25;
    return u_sceneTexel.y * offset + texcoord.y;
}

float smaaSearchYDown(vec2 texcoord, float end) {
    vec2 e = vec2(1.0, 0.0);
    for (int i = 0; i < SMAA_MAX_SEARCH_STEPS; ++i) {
        if (!(texcoord.y < end && e.r > SMAA_SEARCH_EDGE_MIN && e.g == 0.0)) break;
        e = texture2D(u_scene, texcoord).rg;
        texcoord = vec2(0.0, 2.0) * u_sceneTexel + texcoord;
    }
    float offset = -(255.0 / 127.0) * smaaSearchLength(e.gr, 0.5) + 3.25;
    return -u_sceneTexel.y * offset + texcoord.y;
}

vec2 smaaArea(vec2 dist, float e1, float e2) {
    vec2 texcoord = SMAA_AREATEX_MAX_DISTANCE * smaaRound(4.0 * vec2(e1, e2)) + dist;
    texcoord = SMAA_AREATEX_PIXEL_SIZE * texcoord + 0.5 * SMAA_AREATEX_PIXEL_SIZE;
    return texture2D(area, texcoord * vec2(area_rect.z, -area_rect.w)).rg;
}

void smaaHorizontalCorner(inout vec2 weights, vec4 texcoord, vec2 d) {
    vec2 leftRight = step(d.xy, d.yx);
    vec2 rounding = (1.0 - SMAA_CORNER_ROUNDING_NORM) * leftRight;
    rounding /= leftRight.x + leftRight.y;

    vec2 factor = vec2(1.0);
    factor.x -= rounding.x * smaaEdgeAt(texcoord.xy, vec2(0.0, 1.0)).r;
    factor.x -= rounding.y * smaaEdgeAt(texcoord.zw, vec2(1.0, 1.0)).r;
    factor.y -= rounding.x * smaaEdgeAt(texcoord.xy, vec2(0.0, -2.0)).r;
    factor.y -= rounding.y * smaaEdgeAt(texcoord.zw, vec2(1.0, -2.0)).r;
    weights *= clamp(factor, vec2(0.0), vec2(1.0));
}

void smaaVerticalCorner(inout vec2 weights, vec4 texcoord, vec2 d) {
    vec2 leftRight = step(d.xy, d.yx);
    vec2 rounding = (1.0 - SMAA_CORNER_ROUNDING_NORM) * leftRight;
    rounding /= leftRight.x + leftRight.y;

    vec2 factor = vec2(1.0);
    factor.x -= rounding.x * smaaEdgeAt(texcoord.xy, vec2(1.0, 0.0)).g;
    factor.x -= rounding.y * smaaEdgeAt(texcoord.zw, vec2(1.0, 1.0)).g;
    factor.y -= rounding.x * smaaEdgeAt(texcoord.xy, vec2(-2.0, 0.0)).g;
    factor.y -= rounding.y * smaaEdgeAt(texcoord.zw, vec2(-2.0, 1.0)).g;
    weights *= clamp(factor, vec2(0.0), vec2(1.0));
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 t = u_sceneTexel;
    vec2 size = 1.0 / t;
    vec2 pixcoord = uv * size;
    vec4 o0 = t.xyxy * vec4(-0.25, -0.125, 1.25, -0.125) + uv.xyxy;
    vec4 o1 = t.xyxy * vec4(-0.125, -0.25, -0.125, 1.25) + uv.xyxy;
    vec4 o2 =
        t.xxyy * (vec4(-2.0, 2.0, -2.0, 2.0) * float(SMAA_MAX_SEARCH_STEPS)) + vec4(o0.xz, o1.yw);

    vec4 weights = vec4(0.0);
    vec2 e = texture2D(u_scene, uv).rg;

    if (e.g > 0.0) {
        weights.rg = smaaDiagWeights(uv, e);
        if (weights.r == -weights.g) {
            vec2 d;
            vec3 coords;
            coords.x = smaaSearchXLeft(o0.xy, o2.x);
            coords.y = o1.y;
            d.x = coords.x;
            float e1 = texture2D(u_scene, coords.xy).r;
            coords.z = smaaSearchXRight(o0.zw, o2.y);
            d.y = coords.z;
            d = abs(smaaRound(size.xx * d - pixcoord.xx));
            vec2 sqrtD = sqrt(d);
            float e2 = smaaEdgeAt(coords.zy, vec2(1.0, 0.0)).r;
            weights.rg = smaaArea(sqrtD, e1, e2);
            coords.y = uv.y;
            smaaHorizontalCorner(weights.rg, coords.xyzy, d);
        }
        else e.r = 0.0;
    }

    if (e.r > 0.0) {
        vec2 d;
        vec3 coords;
        coords.y = smaaSearchYUp(o1.xy, o2.z);
        coords.x = o0.x;
        d.x = coords.y;
        float e1 = texture2D(u_scene, coords.xy).g;
        coords.z = smaaSearchYDown(o1.zw, o2.w);
        d.y = coords.z;
        d = abs(smaaRound(size.yy * d - pixcoord.yy));
        vec2 sqrtD = sqrt(d);
        float e2 = smaaEdgeAt(coords.xz, vec2(0.0, 1.0)).g;
        weights.ba = smaaArea(sqrtD, e1, e2);
        coords.x = uv.x;
        smaaVerticalCorner(weights.ba, coords.xyxz, d);
    }
    if (!u_transparent) return weights;
    float a = 0.5 + 0.5 * weights.a;
    return vec4(weights.rgb / a, a);
}

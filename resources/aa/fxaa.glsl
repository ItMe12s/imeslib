/*
References used:
NVIDIA FXAA 3.x whitepaper
https://developer.download.nvidia.com/assets/gamedev/files/sdk/11/FXAA_WhitePaper.pdf
Three.js edge search and subpixel blending
https://github.com/mrdoob/three.js/blob/dev/examples/jsm/shaders/FXAAShader.js
Libretro GLSL 1.20 FXAA
https://github.com/libretro/glsl-shaders/blob/master/anti-aliasing/shaders/fxaa.glsl
*/

#include "imes.imeslib/color.glsl"

uniform float threshold;
uniform float subpixel;

const float FXAA_EDGE_THRESHOLD_MIN = 1.0 / 16.0;
const float FXAA_SEARCH_THRESHOLD = 1.0 / 4.0;
const float FXAA_SEARCH_EXTEND = 8.0;

float sampleLuma(vec2 uv) {
    return luma(texture2D(u_scene, uv).rgb);
}

void advanceSearch(
    inout vec2 uv, vec2 direction, float distance, float edgeLuma, float searchThreshold,
    inout float lumaDelta, inout bool reachedEnd
) {
    if (!reachedEnd) {
        uv += direction * distance;
        lumaDelta = sampleLuma(uv) - edgeLuma;
        reachedEnd = abs(lumaDelta) >= searchThreshold;
    }
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 texel = u_sceneTexel;
    float lumaM = sampleLuma(uv);
    float lumaN = sampleLuma(uv + vec2(0.0, texel.y));
    float lumaS = sampleLuma(uv - vec2(0.0, texel.y));
    float lumaE = sampleLuma(uv + vec2(texel.x, 0.0));
    float lumaW = sampleLuma(uv - vec2(texel.x, 0.0));

    float lumaMin = min(lumaM, min(min(lumaN, lumaS), min(lumaE, lumaW)));
    float lumaMax = max(lumaM, max(max(lumaN, lumaS), max(lumaE, lumaW)));
    float lumaRange = lumaMax - lumaMin;

    if (lumaRange < max(FXAA_EDGE_THRESHOLD_MIN, lumaMax * threshold)) return scene;

    float lumaNE = sampleLuma(uv + texel);
    float lumaNW = sampleLuma(uv + vec2(-texel.x, texel.y));
    float lumaSE = sampleLuma(uv + vec2(texel.x, -texel.y));
    float lumaSW = sampleLuma(uv - texel);

    float horizontalEdge = 2.0 * abs(lumaN + lumaS - 2.0 * lumaM) +
        abs(lumaNE + lumaSE - 2.0 * lumaE) + abs(lumaNW + lumaSW - 2.0 * lumaW);
    float verticalEdge = 2.0 * abs(lumaE + lumaW - 2.0 * lumaM) +
        abs(lumaNE + lumaNW - 2.0 * lumaN) + abs(lumaSE + lumaSW - 2.0 * lumaS);
    bool isHorizontal = horizontalEdge >= verticalEdge;

    float positiveLuma = isHorizontal ? lumaN : lumaE;
    float negativeLuma = isHorizontal ? lumaS : lumaW;
    float positiveGradient = abs(positiveLuma - lumaM);
    float negativeGradient = abs(negativeLuma - lumaM);
    float pixelStep = isHorizontal ? texel.y : texel.x;

    float oppositeLuma = positiveLuma;
    float gradient = positiveGradient;
    if (negativeGradient > positiveGradient) {
        pixelStep = -pixelStep;
        oppositeLuma = negativeLuma;
        gradient = negativeGradient;
    }

    float edgeLuma = 0.5 * (lumaM + oppositeLuma);
    float searchThreshold = gradient * FXAA_SEARCH_THRESHOLD;
    vec2 edgeStep = isHorizontal ? vec2(texel.x, 0.0) : vec2(0.0, texel.y);
    vec2 edgeUv = uv;
    if (isHorizontal) edgeUv.y += 0.5 * pixelStep;
    else edgeUv.x += 0.5 * pixelStep;

    vec2 positiveUv = edgeUv;
    vec2 negativeUv = edgeUv;
    float positiveDelta = 0.0;
    float negativeDelta = 0.0;
    bool positiveReached = false;
    bool negativeReached = false;

    advanceSearch(positiveUv, edgeStep, 1.0, edgeLuma, searchThreshold, positiveDelta, positiveReached);
    advanceSearch(
        negativeUv, -edgeStep, 1.0, edgeLuma, searchThreshold, negativeDelta, negativeReached
    );
    advanceSearch(positiveUv, edgeStep, 1.5, edgeLuma, searchThreshold, positiveDelta, positiveReached);
    advanceSearch(
        negativeUv, -edgeStep, 1.5, edgeLuma, searchThreshold, negativeDelta, negativeReached
    );
    advanceSearch(positiveUv, edgeStep, 2.0, edgeLuma, searchThreshold, positiveDelta, positiveReached);
    advanceSearch(
        negativeUv, -edgeStep, 2.0, edgeLuma, searchThreshold, negativeDelta, negativeReached
    );
    advanceSearch(positiveUv, edgeStep, 2.0, edgeLuma, searchThreshold, positiveDelta, positiveReached);
    advanceSearch(
        negativeUv, -edgeStep, 2.0, edgeLuma, searchThreshold, negativeDelta, negativeReached
    );
    advanceSearch(positiveUv, edgeStep, 2.0, edgeLuma, searchThreshold, positiveDelta, positiveReached);
    advanceSearch(
        negativeUv, -edgeStep, 2.0, edgeLuma, searchThreshold, negativeDelta, negativeReached
    );
    advanceSearch(positiveUv, edgeStep, 4.0, edgeLuma, searchThreshold, positiveDelta, positiveReached);
    advanceSearch(
        negativeUv, -edgeStep, 4.0, edgeLuma, searchThreshold, negativeDelta, negativeReached
    );

    if (!positiveReached) positiveUv += edgeStep * FXAA_SEARCH_EXTEND;
    if (!negativeReached) negativeUv -= edgeStep * FXAA_SEARCH_EXTEND;

    float positiveDistance = isHorizontal ? positiveUv.x - uv.x : positiveUv.y - uv.y;
    float negativeDistance = isHorizontal ? uv.x - negativeUv.x : uv.y - negativeUv.y;
    bool usePositive = positiveDistance <= negativeDistance;
    float nearestDistance = min(positiveDistance, negativeDistance);
    float edgeBlend = 0.5 - nearestDistance / (positiveDistance + negativeDistance);
    float endpointDelta = usePositive ? positiveDelta : negativeDelta;
    bool endpointReached = usePositive ? positiveReached : negativeReached;
    bool correctVariation = (endpointDelta < 0.0) != (lumaM < edgeLuma);
    if (!endpointReached || !correctVariation) edgeBlend = 0.0;

    float neighborhoodLuma =
        (2.0 * (lumaN + lumaS + lumaE + lumaW) + lumaNE + lumaNW + lumaSE + lumaSW) / 12.0;
    float subpixelBlend = clamp(abs(neighborhoodLuma - lumaM) / lumaRange, 0.0, 1.0);
    subpixelBlend = smoothstep(0.0, 1.0, subpixelBlend);
    subpixelBlend *= subpixelBlend * subpixel;

    float finalBlend = max(edgeBlend, subpixelBlend);
    vec2 finalUv = uv;
    if (isHorizontal) finalUv.y += pixelStep * finalBlend;
    else finalUv.x += pixelStep * finalBlend;

    vec4 result = straightAlpha(texture2D(u_scene, finalUv));
    return vec4(result.rgb, u_transparent ? result.a : scene.a);
}

#include "imes.imeslib/mat_common.glsl"
#include "imes.imeslib/noise.glsl"

const float REVEAL_OCTAVE_MIX = 0.65;
const float REVEAL_OCTAVE_SCALE = 2.3;
const float REVEAL_EDGE_SOFT = 0.03;

float revealField(vec2 n, float scale, float offset, float w, float progress) {
    float f = REVEAL_OCTAVE_MIX * snoise(n * scale) +
        (1.0 - REVEAL_OCTAVE_MIX) * snoise(n * scale * REVEAL_OCTAVE_SCALE + offset);
    f = clamp(f * 0.6 + 0.5, 0.0, 1.0);
    return f * (1.0 - w) + w - progress * (1.0 + w);
}

float revealAlpha(float a, float k) {
    return a * smoothstep(0.0, REVEAL_EDGE_SOFT, k);
}

float glowCurve(float amount, float spread, float gain) {
    return clamp((1.0 - pow(1.0 - clamp(amount, 0.0, 1.0), spread)) * gain, 0.0, 1.0);
}

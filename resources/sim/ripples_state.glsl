#include "imes.imeslib/hash.glsl"
#include "imes.imeslib/sim_common.glsl"

uniform float damping;
uniform float c2;
uniform float brush;
uniform float radius;
uniform float rain;

const float RAIN_FPS = 30.0;
const float RAIN_PERIOD = 4093.0;
const float DEAD_BAND = 0.00004;

float heightAt(vec2 uv) {
    vec4 p = texture2D(u_prev, uv);
    return dot(p, vec4(1.0)) == 0.0 ? 0.0 : simSigned(unpack16(p.rg));
}

float drop(vec2 uv, vec2 at, float r) {
    float d = length((uv - at) * u_resolution) / (u_px * r);
    return exp(-d * d * 2.0);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec4 p = texture2D(u_prev, uv);
    bool empty = dot(p, vec4(1.0)) == 0.0;
    float h = empty ? 0.0 : simSigned(unpack16(p.rg));
    float old = empty ? 0.0 : simSigned(unpack16(p.ba));
    vec2 o = u_texel;
    float lap = heightAt(uv + vec2(o.x, 0.0)) + heightAt(uv - vec2(o.x, 0.0)) +
        heightAt(uv + vec2(0.0, o.y)) + heightAt(uv - vec2(0.0, o.y)) - 4.0 * h;
    float n = (2.0 * h - old + min(c2, 0.5) * lap) * damping;
    n -= brush * 0.15 * drop(uv, u_anchor, radius);
    float tick = floor(u_time * RAIN_FPS);
    if (rain > 0.0 && fract(u_time * RAIN_FPS) < u_delta * RAIN_FPS) {
        float t = mod(tick, RAIN_PERIOD);
        if (hash11(t * 0.731) < rain / RAIN_FPS) {
            vec2 at = vec2(hash11(t * 1.37 + 3.1), hash11(t * 2.11 + 7.7));
            n -= 0.5 * drop(uv, at, radius * 0.5);
        }
    }
    n = abs(n) < DEAD_BAND ? 0.0 : n;
    return vec4(pack16(simEncode(n)), pack16(simEncode(h)));
}

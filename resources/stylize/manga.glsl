uniform vec2 thresholds;
uniform float tone;
uniform float frequency;
uniform float angle;
uniform float linewidth;
uniform float linestrength;
uniform vec4 ink;
uniform vec4 paper;
uniform float amount;

float lumaAt(vec2 p) {
    return dot(texture2D(u_scene, p).rgb, vec3(0.2126, 0.7152, 0.0722));
}

vec4 effect(vec4 scene, vec2 uv) {
    float l = dot(scene.rgb, vec3(0.2126, 0.7152, 0.0722));
    float w = 0.02;
    float black = 1.0 - smoothstep(thresholds.x - w, thresholds.x + w, l);
    float gray = smoothstep(thresholds.x - w, thresholds.x + w, l) *
        (1.0 - smoothstep(thresholds.y - w, thresholds.y + w, l));

    float freq = max(frequency, 2.0) * u_px;
    float a = radians(angle);
    float s = sin(a);
    float c = cos(a);
    vec2 pix = uv * u_resolution;
    vec2 q = vec2(c * pix.x + s * pix.y, -s * pix.x + c * pix.y) / freq;
    float d = length(fract(q) - 0.5) - sqrt(clamp(tone, 0.0, 1.0)) * 0.564;
    float dotCover = 1.0 - smoothstep(-0.5 / freq, 0.5 / freq, d);

    vec2 o = u_sceneTexel * linewidth * u_px;
    float tl = lumaAt(uv + vec2(-o.x, o.y));
    float t = lumaAt(uv + vec2(0.0, o.y));
    float tr = lumaAt(uv + o);
    float le = lumaAt(uv + vec2(-o.x, 0.0));
    float ri = lumaAt(uv + vec2(o.x, 0.0));
    float bl = lumaAt(uv - o);
    float b = lumaAt(uv + vec2(0.0, -o.y));
    float br = lumaAt(uv + vec2(o.x, -o.y));
    float gx = (tr + 2.0 * ri + br) - (tl + 2.0 * le + bl);
    float gy = (tl + 2.0 * t + tr) - (bl + 2.0 * b + br);
    float line = smoothstep(0.25, 0.75, length(vec2(gx, gy)) * linestrength);

    float cover = max(max(black, gray * dotCover), line);
    vec3 rgb = mix(paper.rgb, ink.rgb, cover);
    return vec4(mix(scene.rgb, rgb, amount), scene.a);
}

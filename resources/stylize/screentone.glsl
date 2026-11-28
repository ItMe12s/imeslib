uniform int mode;
uniform float frequency;
uniform float angle;
uniform vec4 ink;
uniform vec4 paper;
uniform float amount;

vec2 toCell(vec2 pix, float a, float freq) {
    float s = sin(a);
    float c = cos(a);
    return vec2(c * pix.x + s * pix.y, -s * pix.x + c * pix.y) / freq;
}

vec2 fromCell(vec2 q, float a, float freq) {
    float s = sin(a);
    float c = cos(a);
    q *= freq;
    return vec2(c * q.x - s * q.y, s * q.x + c * q.y);
}

float toneOf(vec3 rgb, int ch) {
    if (ch == 4) return 1.0 - dot(rgb, vec3(0.2126, 0.7152, 0.0722));
    vec3 cmy = 1.0 - rgb;
    float k = min(min(cmy.x, cmy.y), cmy.z);
    if (ch == 3) return k;
    vec3 sel = vec3(float(ch == 0), float(ch == 1), float(ch == 2));
    return dot(cmy - k, sel) / max(1.0 - k, 0.001);
}

float screenCover(vec2 pix, float a, float freq, int ch, bool lines) {
    vec2 q = toCell(pix, a, freq);
    vec2 id = floor(q);
    vec2 center = lines ? vec2(q.x, id.y + 0.5) : id + 0.5;
    vec2 cuv = fromCell(center, a, freq) / u_resolution;
    float tone = clamp(toneOf(sceneAt(cuv).rgb, ch), 0.0, 1.0);
    vec2 f = q - id - 0.5;
    float w = 0.5 / freq;
    float d = lines ? abs(f.y) - tone * 0.5 : length(f) - sqrt(tone) * 0.564;
    float cover = 1.0 - smoothstep(-w, w, d);
    if (!lines) cover = max(cover, smoothstep(0.9, 1.0, tone));
    return cover * smoothstep(0.0, 0.03, tone);
}

vec4 effect(vec4 scene, vec2 uv) {
    vec2 pix = uv * u_resolution;
    float a = radians(angle);
    float freq = max(frequency, 2.0) * u_px;
    vec3 rgb;
    if (mode == 2) {
        rgb = paper.rgb;
        rgb *=
            mix(vec3(1.0), vec3(0.0, 0.7, 0.95), screenCover(pix, a + radians(15.0), freq, 0, false));
        rgb *=
            mix(vec3(1.0), vec3(0.93, 0.0, 0.55), screenCover(pix, a + radians(75.0), freq, 1, false));
        rgb *= mix(vec3(1.0), vec3(1.0, 0.95, 0.0), screenCover(pix, a, freq, 2, false));
        rgb *= mix(
            vec3(1.0), vec3(0.07, 0.07, 0.08), screenCover(pix, a + radians(45.0), freq, 3, false)
        );
    }
    else {
        float cover = screenCover(pix, a, freq, 4, mode == 1);
        rgb = mix(paper.rgb, ink.rgb, cover * ink.a);
    }
    return vec4(mix(scene.rgb, rgb, amount), scene.a);
}

#version 440
// The core of the home screen: a neon wire body with glass faces. The body depends on the
// profile and one flows into another: crystal, armillary sphere, star.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float time;
    float shape;    // 0..2, fractional while switching
    float energy;   // 0..1, sound and events
    float kick;     // 0..1 progress of the shock ring, 1 = none
    vec4 accent;
    vec4 accent2;
    vec4 flash;     // rgb = colour of the last event, a = strength
    vec2 tilt;      // mouse
};

const float PI = 3.14159265;
vec3 nc, pab, pbc, pca;

void initFold()
{
    float c = cos(PI / 5.0), s = sqrt(0.75 - c * c);
    nc = vec3(-0.5, -c, s);
    pab = vec3(0.0, 0.0, 1.0);
    pbc = normalize(vec3(s, 0.0, 0.5));
    pca = normalize(vec3(0.0, s, c));
}

vec3 fold(vec3 p)
{
    for (int i = 0; i < 5; i++) {
        p.xy = abs(p.xy);
        p -= 2.0 * min(0.0, dot(p, nc)) * nc;
    }
    return p;
}

mat2 rot(float a) { float c = cos(a), s = sin(a); return mat2(c, -s, s, c); }

float torus(vec3 p, float r, float w) { return length(vec2(length(p.xz) - r, p.y)) - w; }

float segments(vec3 q, vec3 v)
{
    vec3 d = q - v;
    float a = length(d - min(0.0, d.x) * vec3(1, 0, 0));
    float b = length(d - min(0.0, d.y) * vec3(0, 1, 0));
    float c = length(d - min(0.0, dot(d, nc)) * nc);
    return min(min(a, b), c);
}

float solid(vec3 q, vec3 v)
{
    vec3 d = q - v;
    return max(max(dot(d, pab), dot(d, pbc)), dot(d, pca));
}

// x = neon edges, y = glass, z = inner neon of the second colour
vec3 crystal(vec3 p)
{
    vec3 q = fold(p);
    vec3 v = normalize(pca + 0.22 * pab + 0.10 * pbc) * 1.06;
    // a second body inside, turning the other way
    vec3 k = p;
    k.xz *= rot(-time * 0.62);
    k.xy *= rot(time * 0.27);
    vec3 i = fold(k);
    vec3 vi = pbc * (0.50 + 0.10 * energy);
    float heart = length(p) - 0.085 - 0.05 * energy;
    return vec3(segments(q, v) - 0.006, solid(q, v) + 0.035, min(segments(i, vi) - 0.004, heart));
}

vec3 armillary(vec3 p)
{
    vec3 a = p;
    a.xy *= rot(time * 0.42);
    float r = torus(a, 1.10, 0.010);
    vec3 b = p;
    b.yz *= rot(1.1 + time * 0.31);
    r = min(r, torus(b.yxz, 0.95, 0.008));
    vec3 c = p;
    c.xz *= rot(time * 0.55);
    c.xy *= rot(0.7);
    r = min(r, torus(c, 0.80, 0.008));
    // beads on the rings, like planets
    float w = time * 0.8;
    r = min(r, length(a - 1.10 * vec3(cos(w), 0.0, sin(w))) - 0.045);
    r = min(r, length(b.yxz - 0.95 * vec3(cos(-w * 1.3), 0.0, sin(-w * 1.3))) - 0.035);
    // the ball: meridians and parallels
    vec3 g = p;
    g.xz *= rot(-time * 0.25);
    float len = length(g);
    float phi = atan(g.z, g.x), th = acos(clamp(g.y / max(len, 1e-3), -1.0, 1.0));
    float seg = PI / 6.0;
    float dm = abs(mod(phi + seg * 0.5, seg) - seg * 0.5) * max(0.05, sin(th)) * len;
    float dp = abs(mod(th + seg * 0.5, seg) - seg * 0.5) * len;
    float wire = (length(vec2(min(dm, dp), len - 0.56)) - 0.003) * 0.8;
    float heart = len - 0.10 - 0.06 * energy;
    return vec3(r, len - 0.53, min(wire, heart));
}

vec3 star(vec3 p)
{
    vec3 q = fold(p);
    float beat = 0.04 * sin(time * 2.1) + 0.24 * energy;
    float h1 = dot(q, pca), h2 = dot(q, pbc);
    float l1 = 1.14 + beat, l2 = 0.92 - beat * 0.4;
    float s1 = length(q - pca * clamp(h1, 0.0, l1)) - 0.020 * (1.0 - clamp(h1 / l1, 0.0, 1.0)) - 0.003;
    float s2 = length(q - pbc * clamp(h2, 0.0, l2)) - 0.010 * (1.0 - clamp(h2 / l2, 0.0, 1.0)) - 0.002;
    // lines from the tips of the long spikes down to the neighbours: a sharp star, not a ball
    vec3 A = pca * 0.80, B = pbc * 0.50;
    vec3 ab = B - A;
    float web = length(q - A - ab * clamp(dot(q - A, ab) / dot(ab, ab), 0.0, 1.0)) - 0.005;
    vec3 k = p;
    k.xz *= rot(-time * 0.9);
    float inner = segments(fold(k), pca * 0.36) - 0.004;
    float heart = length(p) - 0.09 - 0.07 * energy;
    return vec3(min(s1, web), solid(q, pbc * 0.47), min(min(s2, inner), heart));
}

vec3 map(vec3 p)
{
    float w0 = clamp(1.0 - shape, 0.0, 1.0), w2 = clamp(shape - 1.0, 0.0, 1.0), w1 = 1.0 - w0 - w2;
    vec3 d = vec3(0.0);
    if (w0 > 0.001) d += w0 * crystal(p);
    if (w1 > 0.001) d += w1 * armillary(p);
    if (w2 > 0.001) d += w2 * star(p);
    return d;
}

vec3 normalAt(vec3 p)
{
    vec2 e = vec2(0.002, 0.0);
    float d = map(p).y;
    return normalize(vec3(map(p + e.xyy).y - d, map(p + e.yxy).y - d, map(p + e.yyx).y - d));
}

void main()
{
    initFold();
    vec2 uv = (qt_TexCoord0 - 0.5) * 2.0;
    uv.y = -uv.y;
    float r2 = length(uv);
    vec3 light = vec3(0.0);

    vec3 ro = vec3(0.0, 0.0, 4.2), rd = normalize(vec3(uv * 0.40, -1.0));
    mat2 ry = rot(time * 0.23 + tilt.x), rx = rot(0.42 + 0.12 * sin(time * 0.31) + tilt.y);
    ro.yz *= rx; rd.yz *= rx;
    ro.xz *= ry; rd.xz *= ry;

    // nothing outside of the ball 1.5: the corners cost nothing
    float b = dot(ro, rd), c = dot(ro, ro) - 2.1;
    float disc = b * b - c;
    if (disc > 0.0) {
        float t = -b - sqrt(disc), far = -b + sqrt(disc);
        float through = 1.0;
        bool hit = false;
        vec3 hot = mix(accent.rgb, vec3(1.0), 0.55), hot2 = mix(accent2.rgb, vec3(1.0), 0.6);
        for (int i = 0; i < 80 && t < far; i++) {
            vec3 p = ro + rd * t;
            vec3 d = map(p);
            float e = max(d.x, 0.0), g = max(d.z, 0.0);
            float stepLen = clamp(min(d.x, d.z) * 0.72, 0.010, 0.15);
            // light collected on the way: thin bright thread, coloured halo
            light += through * stepLen * (accent.rgb * 0.0062 / (0.0014 + e * e * 2.2) + hot * 0.00060 / (0.00006 + e * e));
            light += (0.35 + 0.65 * through) * stepLen * (accent2.rgb * 0.0050 / (0.0016 + g * g * 2.6) + hot2 * 0.00042 / (0.00006 + g * g));
            if (!hit && d.y < 0.004) {
                hit = true;
                vec3 n = normalAt(p);
                float fr = pow(1.0 - max(0.0, dot(n, -rd)), 2.6);
                // lamps of the room mirrored in the glass; they stay while the body turns
                vec3 m = reflect(rd, n);
                m.xz *= transpose(ry);
                m.yz *= transpose(rx);
                float s1 = smoothstep(0.70, 0.97, dot(m, normalize(vec3(0.55, 0.75, 0.45))));
                float s2 = smoothstep(0.74, 0.98, dot(m, normalize(vec3(-0.85, 0.05, 0.5))));
                float band = smoothstep(0.10, 0.0, abs(m.y + 0.35 + m.x * 0.2));
                light += accent.rgb * (0.05 + 0.50 * fr) + mix(accent.rgb, vec3(1.0), 0.5) * s1 * 0.42 + accent2.rgb * (s2 * 0.34 + band * 0.16);
                through = 0.42;
            }
            t += stepLen;
        }
    }
    light *= 0.92 + 0.5 * energy;

    // glow of the air and the ring that runs out when something happens
    light += accent.rgb * (0.17 + 0.16 * energy) * exp(-r2 * r2 * 3.4);
    vec3 ringColor = mix(accent.rgb, flash.rgb, flash.a);
    float ring = kick * 1.1;
    light += ringColor * (1.0 - kick) * (0.55 * exp(-abs(r2 - ring) * 42.0) + 0.16 * exp(-abs(r2 - ring) * 9.0)) * step(0.001, kick);
    light += flash.rgb * flash.a * 0.30 * exp(-r2 * r2 * 6.0);

    light = 1.0 - exp(-light * 1.3);
    // keep the hue: bright does not have to mean white
    float top = max(light.r, max(light.g, light.b));
    light = mix(vec3(top) * accent.rgb / max(0.001, max(accent.r, max(accent.g, accent.b))), light, 0.72);
    float edge = smoothstep(1.0, 0.72, r2);
    light *= edge;
    float a = clamp(max(light.r, max(light.g, light.b)), 0.0, 1.0);
    fragColor = vec4(light, a * 0.75) * qt_Opacity;
}

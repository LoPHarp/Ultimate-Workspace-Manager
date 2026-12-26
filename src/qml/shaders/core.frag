#version 440
// The core of the home screen: a neon wire body with glass faces. The body depends on the
// profile and one flows into another: crystal, armillary sphere, star, knot, tesseract,
// helix, gyroscope of a sun, nest of octahedra.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float time;
    float shapeFrom; // 0..7, the body that goes
    float shapeTo;   // and the one that comes
    float morph;     // 0..1 between them
    float heat;      // 0..1, load of the processor
    float beat;      // 0..1, a hit in the music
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

float capsule(vec3 p, vec3 a, vec3 b, float r)
{
    vec3 ab = b - a;
    return length(p - a - ab * clamp(dot(p - a, ab) / dot(ab, ab), 0.0, 1.0)) - r;
}

// a torus knot (2,3): a ribbon that never ends
vec3 knot(vec3 p)
{
    p.xz *= rot(time * 0.2);
    float r = length(p.xz), a = atan(p.z, p.x);
    vec2 c = vec2(r - 0.78, p.y);
    float d = 10.0, d2 = 10.0;
    for (int i = 0; i < 2; i++) {
        float t = (a + 2.0 * PI * float(i)) * 1.5;
        vec2 o = 0.34 * vec2(cos(t + time * 0.9), sin(t + time * 0.9));
        d = min(d, length(c - o));
        d2 = min(d2, length(c + o * 0.45));
    }
    float heart = length(p) - 0.12 - 0.06 * energy;
    return vec3((d - 0.022) * 0.7, (d - 0.07) * 0.7, min((d2 - 0.006) * 0.7, heart));
}

float frame(vec3 p, float s, float w)
{
    p = abs(p) - s;
    vec3 q = abs(p + w) - w;
    return min(min(
        length(max(vec3(p.x, q.y, q.z), 0.0)) + min(max(p.x, max(q.y, q.z)), 0.0),
        length(max(vec3(q.x, p.y, q.z), 0.0)) + min(max(q.x, max(p.y, q.z)), 0.0)),
        length(max(vec3(q.x, q.y, p.z), 0.0)) + min(max(q.x, max(q.y, p.z)), 0.0));
}

// a cube in a cube with their corners tied: the shadow of a tesseract
vec3 tesseract(vec3 p)
{
    float s = 0.74 + 0.06 * energy, k = 0.36 + 0.05 * sin(time * 1.3);
    float outer = frame(p, s, 0.008);
    vec3 a = abs(p);
    float ties = capsule(a, vec3(k), vec3(s), 0.005);
    vec3 q = p;
    q.xz *= rot(time * 0.5);
    q.xy *= rot(time * 0.33);
    float inner = frame(q, k * 0.8, 0.006);
    float heart = length(p) - 0.09 - 0.07 * energy;
    float glass = max(a.x, max(a.y, a.z)) - k;
    return vec3(min(min(outer, ties), frame(p, k, 0.005)), glass, min(inner, heart));
}

vec3 helix(vec3 p)
{
    p.xy *= rot(0.35 * sin(time * 0.4));
    float y = clamp(p.y, -1.05, 1.05);
    float a = y * 3.6 + time * 1.2;
    vec2 o = 0.52 * vec2(cos(a), sin(a));
    float d = min(length(vec3(p.x - o.x, p.y - y, p.z - o.y)), length(vec3(p.x + o.x, p.y - y, p.z + o.y)));
    // the rungs between the two threads
    float step = 0.21;
    float yy = clamp(floor(p.y / step + 0.5), -5.0, 5.0) * step;
    float b = yy * 3.6 + time * 1.2;
    vec3 e = vec3(0.52 * cos(b), yy, 0.52 * sin(b));
    float rung = capsule(p, e, vec3(-e.x, yy, -e.z), 0.004);
    return vec3((d - 0.022) * 0.75, (d - 0.06) * 0.75, min(rung, length(p) - 0.07 - 0.06 * energy));
}

// a ball in a crown of rays, with two belts
vec3 sun(vec3 p)
{
    vec3 q = fold(p);
    float len = length(p);
    float reach = 0.98 + 0.10 * sin(time * 3.0 + p.x * 5.0 + p.y * 4.0) + 0.22 * energy;
    float rays = capsule(q, pab * 0.60, pab * reach, 0.006);
    rays = min(rays, capsule(q, pbc * 0.60, pbc * (reach - 0.2), 0.004));
    vec3 a = p;
    a.xy *= rot(time * 0.6);
    float belt = torus(a, 0.74, 0.006);
    vec3 b = p;
    b.zy *= rot(-time * 0.45);
    belt = min(belt, torus(b.yxz, 0.68, 0.005));
    return vec3(min(rays, belt), len - 0.50, min(abs(len - 0.30) + 0.012 * (1.0 + sin(14.0 * p.y + time * 4.0)), len - 0.13));
}

float octaEdges(vec3 p, float s, float w)
{
    p = abs(p);
    float d = capsule(p, vec3(s, 0.0, 0.0), vec3(0.0, s, 0.0), w);
    d = min(d, capsule(p, vec3(0.0, s, 0.0), vec3(0.0, 0.0, s), w));
    return min(d, capsule(p, vec3(s, 0.0, 0.0), vec3(0.0, 0.0, s), w));
}

// three octahedra, one inside another, each turning its own way
vec3 nest(vec3 p)
{
    float outer = octaEdges(p, 1.12 + 0.08 * energy, 0.007);
    vec3 a = p;
    a.xz *= rot(time * 0.7);
    a.yz *= rot(0.6);
    float mid = octaEdges(a, 0.76, 0.006);
    vec3 b = p;
    b.xy *= rot(-time * 0.9);
    b.xz *= rot(0.8);
    float in_ = octaEdges(b, 0.45, 0.004);
    float glass = (abs(a.x) + abs(a.y) + abs(a.z) - 0.70) * 0.57;
    return vec3(min(outer, mid), glass, min(in_, length(p) - 0.08 - 0.07 * energy));
}

vec3 body(float kind, vec3 p)
{
    if (kind < 0.5) return crystal(p);
    if (kind < 1.5) return armillary(p);
    if (kind < 2.5) return star(p);
    if (kind < 3.5) return knot(p);
    if (kind < 4.5) return tesseract(p);
    if (kind < 5.5) return helix(p);
    if (kind < 6.5) return sun(p);
    return nest(p);
}

vec3 map(vec3 p)
{
    // music makes the whole body breathe
    float s = 1.0 + 0.09 * beat;
    p /= s;
    vec3 d;
    if (morph >= 0.999) d = body(shapeTo, p);
    else if (morph <= 0.001) d = body(shapeFrom, p);
    else d = mix(body(shapeFrom, p), body(shapeTo, p), morph);
    return d * s;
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
        vec3 hot = mix(mix(accent.rgb, vec3(1.0), 0.55), vec3(1.0, 0.72, 0.35), heat * 0.8), hot2 = mix(accent2.rgb, vec3(1.0), 0.6);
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
    light *= 0.92 + 0.5 * energy + 0.25 * beat;
    // a busy processor: embers rise around the body
    if (heat > 0.02) {
        for (int i = 0; i < 14; i++) {
            float f = float(i);
            float life = fract(time * (0.22 + 0.03 * f) * (0.6 + heat) + f * 0.618);
            vec2 at = vec2(sin(f * 12.9) * 0.62 + 0.05 * sin(time * 2.0 + f), -0.75 + life * 1.55);
            light += vec3(1.0, 0.55, 0.18) * heat * (1.0 - life) * 0.00035 / (0.00012 + dot(uv - at, uv - at));
        }
        light += vec3(1.0, 0.45, 0.15) * heat * 0.12 * exp(-r2 * r2 * 2.5);
    }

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

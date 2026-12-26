#version 440
// Dark room lit by one lamp in the colour of the profile. The lamp moves with the page.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 accent;
    vec4 base;
    vec2 size;
    vec2 lamp;      // 0..1
    float power;
    float time;      // the light drifts, very slowly
    vec4 second;     // companion colour of the accent
};

float hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }

void main()
{
    vec2 wander = vec2(sin(time * 0.13), sin(time * 0.17 + 1.0)) * vec2(0.09, 0.07);
    vec2 p = (qt_TexCoord0 - lamp - wander) * size / max(size.x, size.y);
    float d = length(p * vec2(1.0, 1.25));
    float glow = 0.30 * exp(-d * d * 14.0) + 0.17 * exp(-d * 3.4);
    vec3 c = base.rgb + accent.rgb * glow * power;
    // two more clouds of light cross the room on paths of their own
    vec2 aspect = size / max(size.x, size.y);
    vec2 a = (qt_TexCoord0 - vec2(0.5 + 0.42 * sin(time * 0.085 + 2.0), 0.72 + 0.22 * sin(time * 0.115))) * aspect;
    vec2 b = (qt_TexCoord0 - vec2(0.5 + 0.45 * sin(time * 0.065 + 4.6), 0.30 + 0.28 * cos(time * 0.095 + 1.3))) * aspect;
    c += second.rgb * 0.13 * exp(-dot(a, a) * 9.0) + accent.rgb * 0.08 * exp(-dot(b, b) * 12.0);
    // cool counter light from below keeps the far corners from being dead
    c += vec3(0.05, 0.07, 0.13) * smoothstep(0.35, 1.0, qt_TexCoord0.y) * 0.22;
    c += (hash(gl_FragCoord.xy) - 0.5) / 160.0;   // no banding
    fragColor = vec4(c, 1.0) * qt_Opacity;
}

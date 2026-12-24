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
};

float hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }

void main()
{
    vec2 p = (qt_TexCoord0 - lamp) * size / max(size.x, size.y);
    float d = length(p * vec2(1.0, 1.25));
    float glow = 0.30 * exp(-d * d * 14.0) + 0.17 * exp(-d * 3.4);
    vec3 c = base.rgb + accent.rgb * glow * power;
    // cool counter light from below keeps the far corners from being dead
    c += vec3(0.05, 0.07, 0.13) * smoothstep(0.35, 1.0, qt_TexCoord0.y) * 0.22;
    c += (hash(gl_FragCoord.xy) - 0.5) / 160.0;   // no banding
    fragColor = vec4(c, 1.0) * qt_Opacity;
}

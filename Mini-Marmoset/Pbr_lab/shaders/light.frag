#version 330 core

out vec4 FragColor;

uniform vec3 uLightColor;
uniform float uExposure;

vec3 toneMapACES(vec3 x)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
    vec3 color = toneMapACES(uLightColor * uExposure);
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}

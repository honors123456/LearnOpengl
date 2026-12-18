#version 330 core

//环境旋转 + 曝光 + ACES + Gamma
out vec4 FragColor;
in vec3 vWorldDir;

uniform samplerCube uHdrCubeMap; // 上一步用 FBO 烘焙出来的 HDR 立方体贴图
uniform mat3 uEnvRotation;
uniform float uExposure;


//电影级色调映射公式
vec3 toneMapACES(vec3 hdrColor)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((hdrColor * (a * hdrColor + b)) / (hdrColor * (c * hdrColor + d) + e), 0.0, 1.0);
}

void main()
{
    vec3 dir = uEnvRotation * normalize(vWorldDir);     //旋转天空盒
    vec3 envColor = textureLod(uHdrCubeMap,dir,0.0).rgb;//清晰度层级采样，0表示最高分辨率
    vec3 color = toneMapACES(envColor * uExposure);
    color = pow(color, vec3(1.0 / 2.2));    //gamma矫正
    FragColor = vec4(color, 1.0);
}

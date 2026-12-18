#version 330 core

out vec4 FragColor;

in vec3 vWorldPos;  // 世界空间片元位置
in vec3 vNormal;    // 世界空间法线
in vec2 vTexCoords; // 纹理坐标（后续实验 1 接入贴图时使用）

uniform vec3 uCameraPos; // 相机世界坐标

// 直接点光源（最多支持 4 盏）
uniform int uLightCount;
uniform vec3 uLightPositions[4];
uniform vec3 uLightColors[4];

// 物体表面材质属性（纯数值模式，用于实验 0 材质球阵列）
uniform vec3 uAlbedo;    // 基础反照率颜色（线性空间）
uniform float uMetallic; // 金属度 [0, 1]：0 为非金属，1 为纯金属
uniform float uRoughness;// 粗糙度 [0.05, 1]：越小越光滑、高光越集中
uniform float uAo;       // 环境光遮蔽 [0, 1]：只影响间接环境光

// 曝光倍数（用于色调映射前调节整体明暗）
uniform float uExposure;

// 材质采样器
uniform bool uUseMaterialMaps;
uniform sampler2D uAlbedoMap;
uniform sampler2D uMetallicMap;
uniform sampler2D uRoughnessMap;
uniform sampler2D uAoMap;
uniform sampler2D uNormMap;

const float PI = 3.14159265359;

// 1. GGX / Trowbridge-Reitz 法线分布函数（D 项）
// 描述微平面法线朝向半程向量 H 的比例：粗糙度越高，分布越分散，高光越宽越暗。
float distributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness; // Disney 重映射：α = roughness^2，使线性滑块观感更自然
    float a2 = a * a;
    float nDotH = max(dot(N, H), 0.0);
    float denominator = nDotH * nDotH * (a2 - 1.0) + 1.0;
    return a2 / max(PI * denominator * denominator, 0.0001);
}

// 2. Schlick-GGX 几何遮蔽函数（单方向）
// 模拟微平面粗糙凹凸造成的自遮挡／自阴影效应。
float geometrySchlickGGX(float nDotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0; // 直接光照专用 k = (roughness + 1)^2 / 8
    return nDotV / max(nDotV * (1.0 - k) + k, 0.0001);
}

// Smith 几何遮蔽函数（G 项）
// 同时考虑「视线方向遮挡」与「光线方向阴影」，两者相乘。
float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float nDotV = max(dot(N, V), 0.0);
    float nDotL = max(dot(N, L), 0.0);
    return geometrySchlickGGX(nDotV, roughness) * geometrySchlickGGX(nDotL, roughness);
}

// 3. Fresnel-Schlick 菲涅尔方程近似（F 项）
// 描述不同视角下的反射比例：垂直看按基础反射率 f0，掠射角趋近全反射。
vec3 fresnelSchlick(float cosTheta, vec3 f0)
{
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

// ACES 电影级色调映射
// 把高动态范围（HDR，可能远大于 1.0）的线性光照平滑压缩到 [0, 1] 显示范围，防止高光过曝死白。
vec3 toneMapACES(vec3 hdrColor)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((hdrColor * (a * hdrColor + b)) / (hdrColor * (c * hdrColor + d) + e), 0.0, 1.0);
}

vec3 getNormalFromMap()
{
    // 1) 从 [0, 1] 还原回 [-1, 1] 的切线空间法线
    vec3 tangentNormal = texture(uNormMap, vTexCoords).xyz * 2.0 - 1.0;

    // 2) 求相邻像素的世界坐标与 UV 偏导，现场反推切线方向 T
    vec3 Q1 = dFdx(vWorldPos);
    vec3 Q2 = dFdy(vWorldPos);
    vec2 st1 = dFdx(vTexCoords);
    vec2 st2 = dFdy(vTexCoords);

    vec3 N = normalize(vNormal);
    vec3 T = Q1 * st2.t - Q2 * st1.t;
    if (dot(T, T) < 1e-8) return N; // 防止退化 UV 产生 NaN 黑斑

    // 3) 施密特正交化并构造 TBN，将切线法线变换到世界空间
    T = normalize(T - N * dot(N, T));
    vec3 B = -normalize(cross(N, T));
    return normalize(mat3(T, B, N) * tangentNormal);
}

void main()
{
    // PBR 核心思路：最终光照 = 直接光照（多盏光源的 Cook-Torrance BRDF） + 间接光照（环境光 / 后续 IBL）
    vec3 directLightingColor = vec3(0.0);
    vec3 indirectLightingColor = vec3(0.0);

    // 准备表面材质参数，限制边界避免除以零或异常高光
    vec3 albedo = uUseMaterialMaps ? texture(uAlbedoMap,vTexCoords).rgb : uAlbedo;
    float metallic = uUseMaterialMaps? clamp(texture(uMetallicMap,vTexCoords).r+uMetallic, 0.0, 1.0): clamp(uMetallic, 0.0, 1.0);
    float roughness = uUseMaterialMaps? clamp(texture(uRoughnessMap,vTexCoords).r+uRoughness-0.35,0.05,1.0): clamp(uRoughness, 0.05, 1.0);
    float ao = uUseMaterialMaps? texture(uAoMap,vTexCoords).r : uAo;

    // 准备基础几何向量
    vec3 N = uUseMaterialMaps? getNormalFromMap() : normalize(vNormal);               // 表面法线方向
    vec3 V = normalize(uCameraPos - vWorldPos);                                     // 片元指向相机的视线方向

    // 基础反射率 F0：非金属统一近似 0.04，金属直接使用自身反照率 albedo
    vec3 f0 = mix(vec3(0.04), albedo, metallic);

    // -------------------- 一、直接光照（逐光源累加） --------------------
    int lightCount = clamp(uLightCount, 0, 4);
    for (int i = 0; i < lightCount; ++i) {
        // 1) 计算光线方向、距离与平方反比衰减后的入射辐照度（radiance）
        vec3 toLight = uLightPositions[i] - vWorldPos;
        float distance = length(toLight);
        vec3 L = toLight / max(distance, 0.0001);
        vec3 H = normalize(V + L); // 半程向量：视线与光线的角平分方向

        float attenuation = 1.0 / max(distance * distance, 0.0001);
        vec3 radiance = uLightColors[i] * attenuation;

        // 2) 计算 Cook-Torrance 微平面模型三大核心项（D、G、F）
        float ndf = distributionGGX(N, H, roughness);          // D：法线分布
        float geometry = geometrySmith(N, V, L, roughness);    // G：几何遮蔽
        vec3 fresnel = fresnelSchlick(max(dot(H, V), 0.0), f0);// F：菲涅尔反射率

        // 3) 镜面高光反射项：f_specular = (D * G * F) / (4 * (N·V) * (N·L))
        vec3 numerator = ndf * geometry * fresnel;
        float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
        vec3 specular = numerator / denominator;

        // 4) 漫反射项（满足能量守恒：反射光 kS + 折射漫反射光 kD <= 1，且纯金属无漫反射）
        vec3 kS = fresnel;
        vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);
        vec3 diffuse = kD * albedo / PI;

        // 5) 乘以入射辐射度与余弦项 (N·L)，累加本盏光源贡献
        float nDotL = max(dot(N, L), 0.0);
        directLightingColor += (diffuse + specular) * radiance * nDotL;
    }

    // -------------------- 二、间接光照（环境光） --------------------
    // 当前实验 0 暂用常量近似；后续实验 2 接入 IBL 后会替换为 Irradiance + Prefilter + BRDF LUT。
    indirectLightingColor = vec3(0.035) * albedo * ao;

    // -------------------- 三、合成、曝光、色调映射与 Gamma 校正 --------------------
    vec3 color = (directLightingColor + indirectLightingColor) * uExposure;
    color = toneMapACES(color);
    color = pow(color, vec3(1.0 / 2.2)); // 线性空间转 sRGB 显示空间

    FragColor = vec4(color, 1.0);
}

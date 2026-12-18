#version 330 core

//3D方向转向2D全景 UV,采 HDR 贴图
out vec4 FragColor;
in vec3 vLocation;

uniform sampler2D uEquirectangularMap;

const vec2 INV_ATAN = vec2(0.15915494, 0.3183098); // 1/(2*PI), 1/PI

//把一个长度为 1 的 3D 方向向量 v（想象成地球仪中心指向球面某一点的箭头），换算成经度和纬度，再映射到 [0, 1] 的 UV 空间：
vec2 sampleSphericalMap(vec3 v)
{
    vec2 uv = vec2(atan(v.z,v.x),asin(clamp(v.y,-1.0,1.0)));
    uv *= INV_ATAN;
    uv += 0.5;
    return uv;
}

void main()
{
    vec2 uv = sampleSphericalMap(normalize(vLocation));
    vec3 color = texture(uEquirectangularMap,uv).rgb;
    FragColor = vec4(color,1.0);
}

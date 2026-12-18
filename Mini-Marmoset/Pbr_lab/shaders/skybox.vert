#version 330 core

//当前着色器才是真正绘制天空盒
//把一个单位立方体永远画在场景的最远处（背景）
layout (location = 0) in vec3 aPos; //// 输入：中心在原点的单位立方体顶点坐标

uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vWorldDir; //// 输出给片元着色器的 3D 采样方向

void main()
{
    vWorldDir = aPos; //因为立方体中心在原点，顶点坐标就是3D采样方向
    vec4 clipPos = uProjection * uView * vec4(aPos,1.0);
    gl_Position = clipPos.xyww; //按理来说，gl_Position = clipPos的，这样会自动x,y,z除以w分量，但是因为是天空盒，永远垫在所有场景物体的后面，所以z方向必须是1，最远处。
}

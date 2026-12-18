#version 330 core

//hdr贴图通常是一张 2:1 的矩形全景图，它是把三维球面经纬度直接展开成平面。
//需要把这个全景图贴合到立方体的6个面，需要全景转换着色器来转换，cubemap就是这个全景着色器。只是为了生成6个平面2D图片，而不是在立方体中贴合。
//当前顶点着色器的意义在于把立方体的坐标传给片元。并不是为了绘制这个立方体，而是借用这个立方体去采样，生成6张平面2D图片。
layout (location = 0) in vec3 aPos;

uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vLocation;

void main()
{
    vLocation = aPos;
    gl_Position = uProjection * uView * vec4(aPos,1.0);
}

#include "PbrLab.h"

#include <Geometry/MeshGenerator.h>
#include <Geometry/ObjLoader.h>
#include <Logger.h>
#include <Shader/shader.h>

#include <QImage>
#include <QMouseEvent>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLFramebufferObject>
#include <QQuickWindow>
#include <QWheelEvent>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <iostream>

PbrLabRenderer::PbrLabRenderer() = default;

// 在渲染线程释放所有 OpenGL 资源（此时所属 GL 上下文处于当前激活状态）。
PbrLabRenderer::~PbrLabRenderer()
{
    auto *context = QOpenGLContext::currentContext();
    if (!context)
        return;

    auto *gl = context->extraFunctions();
    if (!gl)
        return;

    if (m_sphereVao != 0)
        gl->glDeleteVertexArrays(1, &m_sphereVao);
    if (m_sphereVbo != 0)
        gl->glDeleteBuffers(1, &m_sphereVbo);
    if (m_sphereEbo != 0)
        gl->glDeleteBuffers(1, &m_sphereEbo);

    if (m_meshVao != 0)
        gl->glDeleteVertexArrays(1, &m_meshVao);
    if (m_meshVbo != 0)
        gl->glDeleteBuffers(1, &m_meshVbo);
    if (m_meshEbo != 0)
        gl->glDeleteBuffers(1, &m_meshEbo);

    if (m_meshAlbedoMap != 0)
        gl->glDeleteTextures(1, &m_meshAlbedoMap);
    if(m_meshMetallicMap != 0)
        gl->glDeleteTextures(1, &m_meshMetallicMap);
    if(m_meshRoughnessMap != 0)
        gl->glDeleteTextures(1, &m_meshRoughnessMap);
    if(m_meshAoMap != 0)
        gl->glDeleteTextures(1, &m_meshAoMap);
    if(m_meshNormMap != 0)
        gl->glDeleteTextures(1, &m_meshNormMap);

    if(m_skyBoxVao !=0)
        gl->glDeleteVertexArrays(1,&m_skyBoxVao);
    if(m_skyBoxVbo !=0)
        gl->glDeleteBuffers(1,&m_skyBoxVbo);
    if(m_skyBoxEbo !=0)
        gl->glDeleteBuffers(1,&m_skyBoxEbo);

    if(m_cubeTexture !=0)
        gl->glDeleteTextures(1,&m_cubeTexture);
    if(m_hdrTexture !=0)
        gl->glDeleteTextures(1,&m_hdrTexture);

    m_pbrShader.reset();
    m_lightShader.reset();
}

// 每帧渲染前由 Qt Quick 调用，将 GUI 线程的参数和相机状态安全同步到渲染线程。
void PbrLabRenderer::synchronize(QQuickFramebufferObject *item)
{
    // GUI 线程此时阻塞；仅复制轻量参数与相机快照，不拷贝网格顶点数据。
    auto *lab = static_cast<PbrLab *>(item);
    m_parameters = lab->parameters();
    m_experimentIndex = lab->experimentIndex();
    m_orbit = lab->orbit();
    m_window = lab->window();
}

// 创建本视口专属的离屏帧缓冲对象（包含颜色和深度/模板附件）。
QOpenGLFramebufferObject *PbrLabRenderer::createFramebufferObject(const QSize &size)
{
    QOpenGLFramebufferObjectFormat format;
    format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    return new QOpenGLFramebufferObject(size, format);
}

// 主渲染入口：清屏、初始化资源、计算相机矩阵并按当前实验绘制画面。
void PbrLabRenderer::render()
{
    auto *context = QOpenGLContext::currentContext();
    if (!context)
        return;
    auto *gl = context->extraFunctions();
    if (!gl)
        return;

    // 防止窗口最小化或布局未完成时出现零尺寸除零错误。
    const QSize size = framebufferObject()->size();
    if (size.width() <= 0 || size.height() <= 0) {
        restoreQtState(gl);
        return;
    }

    // 先清空颜色、深度和模板缓冲。
    clearViewport(gl);

    // 初始化资源
    if (!initializeResources(gl)) {
        restoreQtState(gl);
        return;
    }

    // 配置 3D 绘制所需的基础深度测试状态。
    gl->glEnable(GL_DEPTH_TEST);
    gl->glDepthFunc(GL_LESS);
    gl->glDepthMask(GL_TRUE);
    gl->glDisable(GL_CULL_FACE);

    // 由球坐标（偏航角、俯仰角、距离）计算环绕相机位置与观察/投影矩阵。
    const float yaw = glm::radians(m_orbit.x());
    const float pitch = glm::radians(m_orbit.y());
    const float distance = m_orbit.z();
    const glm::vec3 cameraPos(
        distance * std::cos(pitch) * std::cos(yaw),
        distance * std::sin(pitch),
        distance * std::cos(pitch) * std::sin(yaw));
    const glm::mat4 view = glm::lookAt(cameraPos, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 projection = glm::perspective(
        glm::radians(60.0f),
        static_cast<float>(size.width()) / static_cast<float>(size.height()),
        0.1f,
        100.0f);

    if (m_experimentIndex == 0) {
        // 读取右侧面板当前参数，缺失时回退到默认值。
        const float metallicParam = parameterValue("metallic", 0.0f);
        const float roughnessParam = parameterValue("roughness", 0.35f);
        const float exposureParam = parameterValue("exposure", 1.0f);

        // 绘制实验 0：5x5 材质球阵列
        renderSphere(gl, cameraPos, view, projection, metallicParam, roughnessParam, exposureParam);

        // 绘制光源
        renderLight(gl, cameraPos, view, projection, metallicParam, roughnessParam, exposureParam);
    } else if (m_experimentIndex == 1) {
        const float metallicParam = parameterValue("metallic", 0.0f);
        const float roughnessParam = parameterValue("roughness", 0.35f);
        const float exposureParam = parameterValue("exposure", 1.0f);

        // 绘制模型
        renderMesh(gl, cameraPos, view, projection, metallicParam, roughnessParam, exposureParam);

        // 绘制光源
        renderLight(gl, cameraPos, view, projection, metallicParam, roughnessParam, exposureParam);
    } else if (m_experimentIndex == 2) {

    }

    // 恢复 Qt Quick 的 OpenGL 状态。
    restoreQtState(gl);
}

// 从 QML 同步过来的参数表中按键读取浮点值，不存在时返回 fallback。
float PbrLabRenderer::parameterValue(const char *key, float fallback) const
{
    const QVariant value = m_parameters.value(QLatin1String(key));
    return value.isValid() ? value.toFloat() : fallback;
}

// 重置写掩码并清空视口的颜色、深度和模板缓冲。
void PbrLabRenderer::clearViewport(QOpenGLExtraFunctions *gl)
{
    gl->glDisable(GL_SCISSOR_TEST);
    gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl->glDepthMask(GL_TRUE);
    gl->glStencilMask(0xff);
    gl->glClearColor(0.055f, 0.063f, 0.075f, 1.0f);
    gl->glClearDepthf(1.0f);
    gl->glClearStencil(0);
    gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

// 解绑自定义 VAO/着色器/纹理并通知 Qt Quick 重置状态，防止污染界面绘制。
void PbrLabRenderer::restoreQtState(QOpenGLExtraFunctions *gl) const
{
    gl->glBindVertexArray(0);
    gl->glUseProgram(0);
    gl->glDepthMask(GL_TRUE);
    gl->glDepthFunc(GL_LESS);
    gl->glActiveTexture(GL_TEXTURE0);
    gl->glBindTexture(GL_TEXTURE_2D, 0);
    gl->glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    if (m_window)
        m_window->resetOpenGLState();
}

GLuint PbrLabRenderer::loadTexture(QOpenGLExtraFunctions *gl, const std::string &path, bool isSrgb)
{
    // 初始化纹理数据
    QImage image = QImage(QString::fromLocal8Bit(path.c_str()));
    if (image.isNull()) {
        qDebug() << " image read "<<path.c_str() <<" failed!";
        return false;
    }

    image = image.convertToFormat(QImage::Format_RGBA8888).mirrored(false, true);

    GLuint textureMap;
    gl->glGenTextures(1, &textureMap);
    gl->glBindTexture(GL_TEXTURE_2D, textureMap);

    gl->glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    //GL_SRGB8_ALPHA8,采样时 GPU 硬件会自动执行 sRGB 到线性空间的伽马解码，避免渲染管线中多次伽马校正导致画面发灰或过亮。
    gl->glTexImage2D(GL_TEXTURE_2D, 0, isSrgb? GL_SRGB8_ALPHA8 : GL_RGBA8, image.width(), image.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, image.constBits());
    gl->glGenerateMipmap(GL_TEXTURE_2D);

    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    gl->glBindTexture(GL_TEXTURE_2D, 0);

    return textureMap;
}

GLuint PbrLabRenderer::loadCubeTexture(QOpenGLExtraFunctions *gl, std::vector<std::string> &paths, bool isSrgb)
{
    GLuint skyTexture;
    gl->glGenTextures(1,&skyTexture);
    gl->glBindTexture(GL_TEXTURE_CUBE_MAP,skyTexture);
    gl->glPixelStorei(GL_UNPACK_ALIGNMENT,1);

    for(int i=0;i<paths.size();i++)
    {
        int width=0,height=0,channels=0;
        auto data = stbi_load(paths[i].c_str(),&width,&height,&channels,0);
        if(!data)
        {
            std::cerr<<" load cube image failed!"<<std::endl;
            return 0;
        }

        GLenum format = channels == 3? GL_RGB : GL_RGBA;
        gl->glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,format,width,height,0,format,GL_UNSIGNED_BYTE,data);
    }

    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);

    gl->glBindTexture(GL_TEXTURE_CUBE_MAP,0);

    return skyTexture;
}

GLuint PbrLabRenderer::loadHdrTexture(QOpenGLExtraFunctions *gl, const std::string &path, bool isSrgb)
{
    stbi_set_flip_vertically_on_load(true);

    int width=0,height=0,channels=0;
    float* data = stbi_loadf(path.c_str(),&width,&height,&channels,3);
    if(!data)
    {
        qDebug()<<" laod hdr file failed!";
        return 0;
    }

    stbi_set_flip_vertically_on_load(false);

    GLuint hdrTexture;
    gl->glGenTextures(1,&hdrTexture);
    gl->glBindTexture(GL_TEXTURE_2D,hdrTexture);
    gl->glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    gl->glTexImage2D(GL_TEXTURE_2D,0,GL_RGB16F,width,height,0,GL_RGB,GL_FLOAT,data);

    stbi_image_free(data);

    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    gl->glBindTexture(GL_TEXTURE_2D,0);

    return hdrTexture;
}

// 首次渲染时一次性初始化基础 OpenGL 资源（着色器、球体缓冲与摆放坐标）。
bool PbrLabRenderer::initializeResources(QOpenGLExtraFunctions *gl)
{
    // 已尝试过初始化时直接返回资源是否有效，避免编译失败时每帧重复读盘刷屏。
    if (m_initialized)
        return m_pbrShader && m_pbrShader->id() != 0 && m_sphereVao != 0 && m_sphereIndexCount > 0;

    m_initialized = true;

    // 加载并编译 PBR 主着色器与光源指示球着色器
    m_pbrShader = std::make_unique<Shader>("../Pbr_lab/shaders/pbr.vert", "../Pbr_lab/shaders/pbr.frag");
    m_lightShader = std::make_unique<Shader>("../Pbr_lab/shaders/light.vert", "../Pbr_lab/shaders/light.frag");

    if (m_pbrShader->id() == 0) {
        Logger::error(QStringLiteral("Failed to compile core PBR shader"));
        return false;
    }

    initializeSphere(gl);
    initializeMesh(gl);
    initializeLight(gl);

    return true;
}

// 初始化阵列球体
bool PbrLabRenderer::initializeSphere(QOpenGLExtraFunctions *gl)
{
    // 在 CPU 端生成球体网格数据（顶点包含位置、法线、UV 及三角形索引）。
    const marmoset::MeshData sphere = marmoset::MeshGenerator::sphere(0.8f, 64, 32);
    if (sphere.vertices.empty() || sphere.indices.empty())
        return false;

    // 显式创建并绑定 VAO、VBO、EBO，将球体几何上传到 GPU。
    gl->glGenVertexArrays(1, &m_sphereVao);
    gl->glGenBuffers(1, &m_sphereVbo);
    gl->glGenBuffers(1, &m_sphereEbo);

    gl->glBindVertexArray(m_sphereVao);

    gl->glBindBuffer(GL_ARRAY_BUFFER, m_sphereVbo);
    gl->glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sphere.vertices.size() * sizeof(marmoset::Vertex)), sphere.vertices.data(), GL_STATIC_DRAW);

    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_sphereEbo);
    gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(sphere.indices.size() * sizeof(std::uint32_t)), sphere.indices.data(), GL_STATIC_DRAW);

    // 配置顶点属性布局：location 0 位置、location 1 法线、location 2 UV。
    const auto stride = static_cast<GLsizei>(sizeof(marmoset::Vertex));
    gl->glEnableVertexAttribArray(0);
    gl->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offsetof(marmoset::Vertex, position)));

    gl->glEnableVertexAttribArray(1);
    gl->glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offsetof(marmoset::Vertex, normal)));

    gl->glEnableVertexAttribArray(2);
    gl->glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offsetof(marmoset::Vertex, uv)));

    gl->glBindVertexArray(0);
    m_sphereIndexCount = static_cast<GLsizei>(sphere.indices.size());

    // 预计算 5x5 材质球阵列在世界空间中的居中网格坐标。
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            m_spherePositions[static_cast<std::size_t>(row * 5 + col)] = glm::vec3(
                -3.2f + static_cast<float>(col) * 1.6f,
                -3.2f + static_cast<float>(row) * 1.6f,
                0.0f);
        }
    }

    return true;
}

// 绘制实验 0：5x5 材质球阵列（纵轴金属度递增，横轴粗糙度递增，并叠加界面滑块偏移）。
void PbrLabRenderer::renderSphere(QOpenGLExtraFunctions *gl, const glm::vec3 &cameraPos, const glm::mat4 &view, const glm::mat4 &projection, float metallicParam, float roughnessParam, float exposureParam) const
{
    // 绑定 PBR 着色器并上传相机、材质与光源 Uniform。
    m_pbrShader->use();
    m_pbrShader->setMat4("uView", view);
    m_pbrShader->setMat4("uProjection", projection);
    m_pbrShader->setVec3("uCameraPos", cameraPos);
    m_pbrShader->setVec3("uAlbedo", glm::vec3(0.68f, 0.22f, 0.16f));
    m_pbrShader->setFloat("uAo", 1.0f);
    m_pbrShader->setFloat("uExposure", exposureParam);
    m_pbrShader->setInt("uLightCount", m_lightPos.size());
    m_pbrShader->setBool("uUseMaterialMaps", false);
    for (int i = 0; i < m_lightPos.size(); ++i) {
        const std::string idx = std::to_string(i);
        m_pbrShader->setVec3("uLightPositions[" + idx + "]", m_lightPos[i]);
        m_pbrShader->setVec3("uLightColors[" + idx + "]", m_lightColor[i]);
    }

    // 逐个绘制 25 个材质球：不同行列对应不同金属度与粗糙度组合。
    gl->glBindVertexArray(m_sphereVao);
    const float roughnessDelta = roughnessParam - 0.35f;
    for (int row = 0; row < 5; ++row) {
        const float rowMetallic = std::clamp(static_cast<float>(row) / 4.0f + metallicParam * 0.5f, 0.0f, 1.0f);
        for (int col = 0; col < 5; ++col) {
            const float colRoughness = std::clamp(
                0.08f + (static_cast<float>(col) / 4.0f) * 0.84f + roughnessDelta,
                0.05f,
                1.0f);
            const glm::vec3 &pos = m_spherePositions[static_cast<std::size_t>(row * 5 + col)];
            glm::mat4 model = glm::translate(glm::mat4(1.0f), pos);
            model = glm::scale(model, glm::vec3(0.82f));

            m_pbrShader->setMat4("uModel", model);
            m_pbrShader->setFloat("uMetallic", rowMetallic);
            m_pbrShader->setFloat("uRoughness", colRoughness);
            gl->glDrawElements(GL_TRIANGLES, m_sphereIndexCount, GL_UNSIGNED_INT, nullptr);
        }
    }
}

// 初始化光源数据
bool PbrLabRenderer::initializeLight(QOpenGLExtraFunctions *gl)
{
    Q_UNUSED(gl);
    m_lightPos = {
        glm::vec3(4.8f, 4.6f, 5.2f),
        glm::vec3(-5.0f, -2.5f, 4.5f)
    };

    m_lightColor = {
        glm::vec3(155.0f, 142.0f, 118.0f),
        glm::vec3(58.0f, 78.0f, 112.0f)
    };

    return true;
}

// 绘制光源
void PbrLabRenderer::renderLight(QOpenGLExtraFunctions *gl, const glm::vec3 &cameraPos, const glm::mat4 &view, const glm::mat4 &projection, float metallicParam, float roughnessParam, float exposureParam) const
{
    Q_UNUSED(cameraPos);
    Q_UNUSED(metallicParam);
    Q_UNUSED(roughnessParam);

    // 在每个点光源位置绘制发光指示小球，便于直观观察光照方向。
    if (!m_lightShader || m_lightShader->id() == 0)
        return;

    m_lightShader->use();
    m_lightShader->setMat4("uView", view);
    m_lightShader->setMat4("uProjection", projection);
    m_lightShader->setFloat("uExposure", exposureParam);

    gl->glBindVertexArray(m_sphereVao);
    for (int i = 0; i < m_lightPos.size(); ++i) {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), m_lightPos[i]);
        model = glm::scale(model, glm::vec3(0.14f));
        m_lightShader->setMat4("uModel", model);
        // 缩小显示亮度，避免点光源辐射强度过高导致指示球过曝。
        m_lightShader->setVec3("uLightColor", m_lightColor[i] * 0.025f);
        gl->glDrawElements(GL_TRIANGLES, m_sphereIndexCount, GL_UNSIGNED_INT, nullptr);
    }
}

// 初始化Mesh模型数据
bool PbrLabRenderer::initializeMesh(QOpenGLExtraFunctions *gl)
{
    // 读取并解析obj文件
    marmoset::ObjLoader::Result result = marmoset::ObjLoader::load("../assets/models/pbr_model.obj");
    marmoset::MeshData data = result.mesh;

    gl->glGenVertexArrays(1, &m_meshVao);
    gl->glGenBuffers(1, &m_meshVbo);
    gl->glGenBuffers(1, &m_meshEbo);

    gl->glBindVertexArray(m_meshVao);

    gl->glBindBuffer(GL_ARRAY_BUFFER, m_meshVbo);
    gl->glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.vertices.size() * sizeof(marmoset::Vertex)), data.vertices.data(), GL_STATIC_DRAW);

    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_meshEbo);
    gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.indices.size() * sizeof(std::uint32_t)), data.indices.data(), GL_STATIC_DRAW);

    // 配置顶点属性布局：location 0 位置、location 1 法线、location 2 UV。
    const auto stride = static_cast<GLsizei>(sizeof(marmoset::Vertex));
    gl->glEnableVertexAttribArray(0);
    gl->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offsetof(marmoset::Vertex, position)));

    gl->glEnableVertexAttribArray(1);
    gl->glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offsetof(marmoset::Vertex, normal)));

    gl->glEnableVertexAttribArray(2);
    gl->glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offsetof(marmoset::Vertex, uv)));

    gl->glBindVertexArray(0);
    m_meshIndexCount = static_cast<GLsizei>(data.indices.size());

    m_meshAlbedoMap = loadTexture(gl,"../assets/materials/pbr/albedo.png",true);
    m_meshMetallicMap = loadTexture(gl,"../assets/materials/pbr/metallic.png",false);
    m_meshRoughnessMap = loadTexture(gl,"../assets/materials/pbr/roughness.png",false);
    m_meshAoMap = loadTexture(gl,"../assets/materials/pbr/ao.png",false);
    m_meshNormMap = loadTexture(gl,"../assets/materials/pbr/normal.png",false);

    return true;
}

void PbrLabRenderer::renderMesh(QOpenGLExtraFunctions *gl, const glm::vec3 &cameraPos, const glm::mat4 &view, const glm::mat4 &projection, float metallicParam, float roughnessParam, float exposureParam) const
{
    // 绑定 PBR 着色器并上传相机、材质与光源 Uniform。
    m_pbrShader->use();
    m_pbrShader->setMat4("uView", view);
    m_pbrShader->setMat4("uProjection", projection);
    m_pbrShader->setVec3("uCameraPos", cameraPos);
    m_pbrShader->setVec3("uAlbedo", glm::vec3(0.68f, 0.22f, 0.16f));
    m_pbrShader->setFloat("uAo", 1.0f);
    m_pbrShader->setFloat("uExposure", exposureParam);
    m_pbrShader->setInt("uLightCount", m_lightPos.size());
    for (int i = 0; i < m_lightPos.size(); ++i) {
        const std::string idx = std::to_string(i);
        m_pbrShader->setVec3("uLightPositions[" + idx + "]", m_lightPos[i]);
        m_pbrShader->setVec3("uLightColors[" + idx + "]", m_lightColor[i]);
    }

    // 绘制Mesh数据
    gl->glBindVertexArray(m_meshVao);
    const float roughnessDelta = roughnessParam;
    const float rowMetallic = metallicParam;
    const float colRoughness = roughnessDelta;

    glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(0.20f));

    m_pbrShader->setMat4("uModel", model);
    m_pbrShader->setFloat("uMetallic", rowMetallic);
    m_pbrShader->setFloat("uRoughness", colRoughness);
    m_pbrShader->setBool("uUseMaterialMaps", m_meshAlbedoMap != 0);

    // uniform sampler2D uAlbedoMap;
    // uniform sampler2D uMetallicMap;
    // uniform sampler2D uRoughnessMap;
    // uniform sampler2D uAoMap;

    m_pbrShader->setInt("uAlbedoMap", 0);
    gl->glActiveTexture(GL_TEXTURE0);
    gl->glBindTexture(GL_TEXTURE_2D, m_meshAlbedoMap);

    m_pbrShader->setInt("uMetallicMap", 1);
    gl->glActiveTexture(GL_TEXTURE1);
    gl->glBindTexture(GL_TEXTURE_2D, m_meshMetallicMap);

    m_pbrShader->setInt("uRoughnessMap", 2);
    gl->glActiveTexture(GL_TEXTURE2);
    gl->glBindTexture(GL_TEXTURE_2D, m_meshRoughnessMap);

    m_pbrShader->setInt("uAoMap", 3);
    gl->glActiveTexture(GL_TEXTURE3);
    gl->glBindTexture(GL_TEXTURE_2D, m_meshAoMap);

    m_pbrShader->setInt("uNormMap", 4);
    gl->glActiveTexture(GL_TEXTURE4);
    gl->glBindTexture(GL_TEXTURE_2D, m_meshNormMap);

    gl->glDrawElements(GL_TRIANGLES, m_meshIndexCount, GL_UNSIGNED_INT, nullptr);
}

bool PbrLabRenderer::initializeSkyBox(QOpenGLExtraFunctions *gl)
{
    auto cube = marmoset::MeshGenerator::cube(2.0f);
    if (cube.vertices.empty() || cube.indices.empty())
        return false;

    //天空盒顶点数组
    gl->glGenVertexArrays(1,&m_skyBoxVao);
    gl->glGenBuffers(1,&m_skyBoxVbo);
    gl->glGenBuffers(1,&m_skyBoxEbo);

    gl->glBindVertexArray(m_skyBoxVao);

    gl->glBindBuffer(GL_ARRAY_BUFFER,m_skyBoxVbo);
    gl->glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>((cube.vertices.size() * sizeof(marmoset::Vertex))),cube.vertices.data(),GL_STATIC_DRAW);

    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,m_skyBoxEbo);
    gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER,static_cast<GLsizeiptr>((cube.indices.size() * sizeof(std::uint32_t))),cube.indices.data(),GL_STATIC_DRAW);

    // 配置顶点属性布局：location 0 位置、location 1 法线、location 2 UV。
    const auto stride = static_cast<GLsizei>(sizeof(marmoset::Vertex));
    gl->glEnableVertexAttribArray(0);
    gl->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offsetof(marmoset::Vertex, position)));

    gl->glEnableVertexAttribArray(1);
    gl->glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offsetof(marmoset::Vertex, normal)));

    gl->glEnableVertexAttribArray(2);
    gl->glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void *>(offsetof(marmoset::Vertex, uv)));

    gl->glBindVertexArray(0);
    m_skyBoxIndexCount = static_cast<GLsizei>(cube.indices.size());

    //天空盒作为背景，不需要实时渲染，只做离屏渲染
    //加载HDR与着色器
    m_hdrTexture = loadHdrTexture(gl,"../assets/environments/studio.hdr",false);
    Shader enquirectShader("../Pbr_lab/shaders/cubemap.vert","../Pbr_lab/shaders/cubemap.frag");
    m_skyboxShader = std::make_unique<Shader>("../Pbr_lab/shaders/skybox.vert","../Pbr_lab/shaders/skybox.frag");

    return true;
}

void PbrLabRenderer::renderSkyBox(QOpenGLExtraFunctions *gl, const glm::vec3 &cameraPos, const glm::mat4 &view, const glm::mat4 &projection, float metallicParam, float roughnessParam, float exposureParam) const
{
    //
}

// 构造视口项：垂直翻转匹配 OpenGL 坐标系，启用鼠标左键环绕交互。
PbrLab::PbrLab(QQuickItem *parent)
    : QQuickFramebufferObject(parent)
{
    setMirrorVertically(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    setKeepMouseGrab(true);
}

// 由 Qt Quick 在渲染线程中创建对应的 OpenGL 渲染器实例。
QQuickFramebufferObject::Renderer *PbrLab::createRenderer() const
{
    return new PbrLabRenderer;
}

// 接收 QML 参数变更并请求视口重绘。
void PbrLab::setParameters(const QVariantMap &parameters)
{
    if (m_parameters == parameters)
        return;
    m_parameters = parameters;
    emit parametersChanged();
    update();
}

// 切换当前实验索引并触发重绘。
void PbrLab::setExperimentIndex(int experimentIndex)
{
    // 无效索引不进入渲染线程；实验上界由对应 QML 模块的列表约束。
    if (experimentIndex < 0 || m_experimentIndex == experimentIndex)
        return;
    m_experimentIndex = experimentIndex;
    emit experimentIndexChanged();
    update();
}

// 键盘事件暂透传给基类，便于后续按需扩展快捷键交互。
void PbrLab::keyPressEvent(QKeyEvent *event)
{
    QQuickFramebufferObject::keyPressEvent(event);
}

// 左键拖动时更新水平偏航角与俯仰角（限制在 +-89 度防止万向锁翻转）。
void PbrLab::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_rotating || !(event->buttons() & Qt::LeftButton)) {
        event->ignore();
        return;
    }

    const float currentX = static_cast<float>(event->localPos().x());
    const float currentY = static_cast<float>(event->localPos().y());

    const float deltaX = currentX - m_lastPos.x();
    const float deltaY = currentY - m_lastPos.y();
    m_orbit.setX(m_orbit.x() + deltaX * 0.2f);
    m_orbit.setY(glm::clamp(m_orbit.y() + deltaY * 0.2f, -89.0f, 89.0f));

    m_lastPos.setX(currentX);
    m_lastPos.setY(currentY);
    event->accept();
    update();
}

// 左键按下开始环绕旋转并记录起始鼠标坐标。
void PbrLab::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }
    m_rotating = true;
    m_lastPos = QVector2D(event->localPos());
    event->accept();
}

// 左键释放结束环绕旋转。
void PbrLab::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }
    m_rotating = false;
    event->accept();
}

// 失去鼠标抓取时复位旋转状态，避免光标移出窗口后卡在拖动中。
void PbrLab::mouseUngrabEvent()
{
    m_rotating = false;
    QQuickFramebufferObject::mouseUngrabEvent();
}

// 滚轮缩放相机观察距离，限制在 [2, 20] 范围内。
void PbrLab::wheelEvent(QWheelEvent *event)
{
    const float factor = static_cast<float>(event->angleDelta().y()) / 120.0f;
    float orbitDistance = m_orbit.z();
    orbitDistance -= factor * 0.5f;
    orbitDistance = glm::clamp(orbitDistance, 2.0f, 20.0f);
    m_orbit.setZ(orbitDistance);
    event->accept();
    update();
}

// 视口尺寸变化时触发重绘以更新宽高比与投影矩阵。
void PbrLab::geometryChanged(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickFramebufferObject::geometryChanged(newGeometry, oldGeometry);
    update();
}

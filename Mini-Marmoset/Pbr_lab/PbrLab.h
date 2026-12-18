#pragma once

#include <QQuickFramebufferObject>
#include <QVariantMap>
#include <QVector2D>
#include <QVector3D>
#include <QtGui/qopengl.h>

#include <glm/glm.hpp>

#include <array>
#include <memory>
#include <stb_image.h>

class QOpenGLExtraFunctions;
class QQuickWindow;
class Shader;

// PBR / IBL 模块的 QML 视口入口；GUI 线程只维护交互状态与参数，
// 所有 OpenGL 资源创建、烘焙与绘制均交给渲染线程中的 PbrLabRenderer。
class PbrLab : public QQuickFramebufferObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap parameters READ parameters WRITE setParameters NOTIFY parametersChanged)
    Q_PROPERTY(int experimentIndex READ experimentIndex WRITE setExperimentIndex NOTIFY experimentIndexChanged)

public:
    explicit PbrLab(QQuickItem *parent = nullptr);
    Renderer *createRenderer() const override;

    QVector3D orbit() const { return m_orbit; }
    QVariantMap parameters() const { return m_parameters; }
    void setParameters(const QVariantMap &parameters);
    int experimentIndex() const { return m_experimentIndex; }
    void setExperimentIndex(int experimentIndex);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseUngrabEvent() override;
    void wheelEvent(QWheelEvent *event) override;
    void geometryChanged(const QRectF &newGeometry, const QRectF &oldGeometry) override;

signals:
    void parametersChanged();
    void experimentIndexChanged();

private:
    QVariantMap m_parameters;
    int m_experimentIndex = 0;

    // 环绕相机交互状态：x 水平偏航角、y 俯仰角、z 视距
    QVector2D m_lastPos;
    bool m_rotating = false;
    QVector3D m_orbit{90.0f, 2.0f, 11.0f};
};

class PbrLabRenderer : public QQuickFramebufferObject::Renderer
{
public:
    PbrLabRenderer();
    ~PbrLabRenderer() override;

    void synchronize(QQuickFramebufferObject *item) override;
    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override;
    void render() override;

    // 首次渲染时一次性初始化基础 OpenGL 资源（着色器、球体、模型与光源）。
    bool initializeResources(QOpenGLExtraFunctions *gl);

    // 初始化与绘制实验 0：5x5 材质球阵列
    bool initializeSphere(QOpenGLExtraFunctions *gl);
    void renderSphere(QOpenGLExtraFunctions *gl, const glm::vec3 &cameraPos, const glm::mat4 &view, const glm::mat4 &projection, float metallicParam, float roughnessParam, float exposureParam) const;

    // 初始化与绘制点光源指示球
    bool initializeLight(QOpenGLExtraFunctions *gl);
    void renderLight(QOpenGLExtraFunctions *gl, const glm::vec3 &cameraPos, const glm::mat4 &view, const glm::mat4 &projection, float metallicParam, float roughnessParam, float exposureParam) const;

    // 初始化与绘制实验 1：Mesh 模型与材质贴图
    bool initializeMesh(QOpenGLExtraFunctions *gl);
    void renderMesh(QOpenGLExtraFunctions *gl, const glm::vec3 &cameraPos, const glm::mat4 &view, const glm::mat4 &projection, float metallicParam, float roughnessParam, float exposureParam) const;

    //初始化天空盒
    bool initializeSkyBox(QOpenGLExtraFunctions *gl);
    void renderSkyBox(QOpenGLExtraFunctions *gl, const glm::vec3 &cameraPos, const glm::mat4 &view, const glm::mat4 &projection, float metallicParam, float roughnessParam, float exposureParam)const;
private:
    float parameterValue(const char *key, float fallback) const;
    static void clearViewport(QOpenGLExtraFunctions *gl);
    void restoreQtState(QOpenGLExtraFunctions *gl) const;

    GLuint loadTexture(QOpenGLExtraFunctions *gl,const std::string &path,bool isSrgb);
    GLuint loadCubeTexture(QOpenGLExtraFunctions *gl,std::vector<std::string> &paths,bool isSrgb);

    //hdr贴图通常是一张 2:1 的矩形全景图，它是把三维球面经纬度直接展开成平面。
    //需要把这个全景图贴合到立方体的6个面，需要全景转换着色器来转换，cubemap就是这个全景着色器
    GLuint loadHdrTexture(QOpenGLExtraFunctions *gl,const std::string &path,bool isSrgb);
private:
    // 球体 OpenGL 缓冲对象与索引数量
    GLuint m_sphereVao = 0;
    GLuint m_sphereVbo = 0;
    GLuint m_sphereEbo = 0;
    GLsizei m_sphereIndexCount = 0;

    // 3D模型顶点对象，缓冲区，索引
    GLuint m_meshVao = 0;
    GLuint m_meshVbo = 0;
    GLuint m_meshEbo = 0;
    GLsizei m_meshIndexCount = 0;
    GLuint m_meshAlbedoMap = 0;
    GLuint m_meshMetallicMap = 0;
    GLuint m_meshRoughnessMap = 0;
    GLuint m_meshAoMap = 0;
    GLuint m_meshNormMap = 0;

    //天空盒
    GLuint m_skyBoxVao=0;
    GLuint m_skyBoxVbo=0;
    GLuint m_skyBoxEbo=0;
    GLsizei m_skyBoxIndexCount=0;
    GLuint m_hdrTexture=0;
    GLuint m_cubeTexture=0;
    std::unique_ptr<Shader> m_skyboxShader;
    GLuint m_skyBoxFBO=0;


    // 着色器程序与 5x5 球体坐标缓存
    std::unique_ptr<Shader> m_pbrShader;
    std::unique_ptr<Shader> m_lightShader;
    std::array<glm::vec3, 25> m_spherePositions{};

    // 光源位置和颜色
    std::array<glm::vec3, 2> m_lightPos{};
    std::array<glm::vec3, 2> m_lightColor{};

    // 从 GUI 线程同步过来的状态快照
    QVector3D m_orbit{90.0f, 2.0f, 11.0f};
    QVariantMap m_parameters;
    int m_experimentIndex = 0;
    QQuickWindow *m_window = nullptr;

    // 标记基础 GL 资源是否已执行过首次初始化
    bool m_initialized = false;
};

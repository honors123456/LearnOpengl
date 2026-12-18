#include "ProfileLab.h"

#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QQuickWindow>

ProfileLabRenderer::ProfileLabRenderer() = default;
ProfileLabRenderer::~ProfileLabRenderer() = default;

void ProfileLabRenderer::synchronize(QQuickFramebufferObject *item)
{
    // 此时 GUI 线程被阻塞；复制快照后，render() 不再访问 QML 对象。
    auto *lab = static_cast<ProfileLab *>(item);
    m_parameters = lab->parameters();
    m_experimentIndex = lab->experimentIndex();
    m_window = lab->window();
}

QOpenGLFramebufferObject *ProfileLabRenderer::createFramebufferObject(const QSize &size)
{
    QOpenGLFramebufferObjectFormat format;
    format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    return new QOpenGLFramebufferObject(size, format);
}

void ProfileLabRenderer::render()
{
    // Qt 已绑定本视口 FBO 并设置 viewport；当前只清屏，不模拟实验结果。
    auto *gl = QOpenGLContext::currentContext()->functions();
    gl->glDisable(GL_SCISSOR_TEST);
    gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl->glDepthMask(GL_TRUE);
    gl->glStencilMask(0xff);
    gl->glClearColor(0.055f, 0.063f, 0.075f, 1.0f);
    gl->glClearDepthf(1.0f);
    gl->glClearStencil(0);
    gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    // 与 Qt Quick 共用上下文，返回前恢复其依赖的 GL 状态。
    if (m_window)
        m_window->resetOpenGLState();
}

ProfileLab::ProfileLab(QQuickItem *parent)
    : QQuickFramebufferObject(parent)
{
    setMirrorVertically(true);
}

QQuickFramebufferObject::Renderer *ProfileLab::createRenderer() const
{
    return new ProfileLabRenderer;
}

void ProfileLab::setParameters(const QVariantMap &parameters)
{
    if (m_parameters == parameters)
        return;
    m_parameters = parameters;
    emit parametersChanged();
    update();
}

void ProfileLab::setExperimentIndex(int experimentIndex)
{
    // 无效索引不进入渲染线程；实验上界由对应 QML 模块的列表约束。
    if (experimentIndex < 0 || m_experimentIndex == experimentIndex)
        return;
    m_experimentIndex = experimentIndex;
    emit experimentIndexChanged();
    update();
}
#pragma once

#include <QQuickFramebufferObject>
#include <QVariantMap>

class QQuickWindow;

// 本模块的 QML 视口入口；GUI 线程只保存属性，GL 操作交给 Renderer。
class DeferredLab : public QQuickFramebufferObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap parameters READ parameters WRITE setParameters NOTIFY parametersChanged)
    Q_PROPERTY(int experimentIndex READ experimentIndex WRITE setExperimentIndex NOTIFY experimentIndexChanged)

public:
    explicit DeferredLab(QQuickItem *parent = nullptr);
    Renderer *createRenderer() const override;

    QVariantMap parameters() const { return m_parameters; }
    void setParameters(const QVariantMap &parameters);
    int experimentIndex() const { return m_experimentIndex; }
    void setExperimentIndex(int experimentIndex);

signals:
    void parametersChanged();
    void experimentIndexChanged();

private:
    QVariantMap m_parameters;
    int m_experimentIndex = 0;
};

// 每个 lab 独立实现渲染，后续算法和 GL 资源放在本模块内部。
class DeferredLabRenderer : public QQuickFramebufferObject::Renderer
{
public:
    DeferredLabRenderer();
    ~DeferredLabRenderer() override;

    void synchronize(QQuickFramebufferObject *item) override;
    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override;
    void render() override;

private:
    QVariantMap m_parameters;
    int m_experimentIndex = 0;
    QQuickWindow *m_window = nullptr;
};
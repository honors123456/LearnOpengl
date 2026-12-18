import QtQuick 2.12
import Marmoset.Labs 1.0
import QtQml 2.12

// RenderDoc 抓帧标注与真实 GPU Pass 计时的界面配置；继承公共模块契约，目前不包含实际 GPU 渲染。
LabModule {
    id: moduleRoot
    // 当前模块独立创建 OpenGL 视口；参数和实验选择同步给 C++ 渲染器。
    viewportComponent: Component {
        ProfileLab {
            parameters: moduleRoot.parameters
            experimentIndex: moduleRoot.experimentIndex
        }
    }

    // 定义模块身份、显示标题和渲染实现的接入目录。
    moduleId: "profile"
    title: "Profiling"
    subtitle: "RenderDoc 抓帧与 GPU 计时"
    entryPath: "profile_lab/render/"
    // 实验导航使用的标题和说明，选择实验只改变界面状态。
    experiments: [
        {
            "title": "GPU Pass 计时",
            "description": "使用 GL_TIME_ELAPSED 查询对象与多帧环缓采集各渲染 Pass 真实 GPU 耗时。"
        },
        {
            "title": "RenderDoc 抓帧与标注",
            "description": "接入 glPushDebugGroup 阶段标注与 RenderDoc In-App API 触发单帧捕获。"
        },
        {
            "title": "负载与瓶颈对照",
            "description": "调节绘制调用与过绘层数，结合 RenderDoc 事件树和 GPU 计时定位瓶颈。"
        }
    ]
    // 本模块参数默认值；创建模块和点击重置时复制到当前参数。
    defaults: ({"passCount":4,"drawCallCount":64,"overdrawLayers":2,"queryBufferFrames":3})
    // 参数编辑器的声明式规格：键名、标签、范围、步长和显示小数位。
    parameterSpecs: [
        {
            "key": "passCount",
            "label": "计时 Pass 数量",
            "from": 1,
            "to": 8,
            "step": 1,
            "decimals": 0
        },
        {
            "key": "drawCallCount",
            "presets": [{"label":"64","value":64},{"label":"256","value":256},{"label":"1024","value":1024}],
            "label": "绘制调用数",
            "from": 1,
            "to": 2048,
            "step": 1,
            "decimals": 0
        },
        {
            "key": "overdrawLayers",
            "label": "过绘层数",
            "from": 1,
            "to": 16,
            "step": 1,
            "decimals": 0
        },
        {
            "key": "queryBufferFrames",
            "editor": "integer",
            "label": "查询延迟帧数",
            "from": 2,
            "to": 6,
            "step": 1,
            "decimals": 0
        }
    ]
    // 预留渲染管线阶段及接入说明，这些定义不表示对应 GPU Pass 已执行。
    stages: [
        {
            "title": "调试组标注",
            "description": "为各渲染阶段包装 glPushDebugGroup／glPopDebugGroup，供 RenderDoc 分层查看。"
        },
        {
            "title": "GPU Timer Query",
            "description": "按帧轮转 GL_TIME_ELAPSED 查询，无阻塞读取历史帧真实耗时，不伪造数据。"
        },
        {
            "title": "RenderDoc 捕获",
            "description": "可选检测 renderdoc.dll 并触发单帧捕获；未挂载调试器时安全退化为无操作。"
        },
        {
            "title": "耗时回传与记录",
            "description": "汇总各 Pass 毫秒耗时回传界面状态，并在日志记录异常尖峰帧。"
        }
    ]
}

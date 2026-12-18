import QtQuick 2.12
import Marmoset.Labs 1.0
import QtQml 2.12

// 方向光阴影贴图与 PCF 软阴影的界面配置；继承公共模块契约，目前不包含实际 GPU 渲染。
LabModule {
    id: moduleRoot
    // 当前模块独立创建 OpenGL 视口；参数和实验选择同步给 C++ 渲染器。
    viewportComponent: Component {
        ShadowLab {
            parameters: moduleRoot.parameters
            experimentIndex: moduleRoot.experimentIndex
        }
    }

    // 定义模块身份、显示标题和渲染实现的接入目录。
    moduleId: "shadow"
    title: "Shadow"
    subtitle: "方向光阴影与 PCF"
    entryPath: "shadow_lab/render/"
    // 实验导航使用的标题和说明，选择实验只改变界面状态。
    experiments: [
        {
            "title": "方向光基础阴影",
            "description": "从方向光正交视角生成深度贴图，在主视口完成基础阴影投射与接收。"
        },
        {
            "title": "PCF 软阴影与偏移",
            "description": "比较硬阴影与 PCF 多重采样软边缘，观察阴影偏移对阴影粉刺和悬浮的影响。"
        },
        {
            "title": "深度图调试视图",
            "description": "可视化光源深度附件与覆盖范围，排查分辨率、近远平面与边界裁剪问题。"
        }
    ]
    // 本模块参数默认值；创建模块和点击重置时复制到当前参数。
    defaults: ({"shadowMapSize":1024,"pcfRadius":2,"shadowBias":0.005,"lightElevation":45})
    // 参数编辑器的声明式规格：键名、标签、范围、步长和显示小数位。
    parameterSpecs: [
        {
            "key": "shadowMapSize",
            "presets": [{"label":"512","value":512},{"label":"1024","value":1024},{"label":"2048","value":2048}],
            "label": "阴影贴图分辨率",
            "from": 512,
            "to": 4096,
            "step": 512,
            "decimals": 0
        },
        {
            "key": "pcfRadius",
            "label": "PCF 采样半径",
            "from": 0,
            "to": 5,
            "step": 1,
            "decimals": 0
        },
        {
            "key": "shadowBias",
            "label": "阴影偏移",
            "from": 0,
            "to": 0.05,
            "step": 0.001,
            "decimals": 3
        },
        {
            "key": "lightElevation",
            "label": "光源仰角 / °",
            "from": 10,
            "to": 85,
            "step": 1,
            "decimals": 0
        }
    ]
    // 预留渲染管线阶段及接入说明，这些定义不表示对应 GPU Pass 已执行。
    stages: [
        {
            "title": "光源深度阶段",
            "description": "按方向光正交矩阵渲染投射体深度，写入仅深度 FBO 附件。"
        },
        {
            "title": "阴影采样与 PCF",
            "description": "将片元变换至光源裁剪空间，结合偏移与邻域核采样计算遮挡因子。"
        },
        {
            "title": "主视口光照",
            "description": "将阴影因子作用于直接光照分量，保留环境光避免纯黑阴影。"
        },
        {
            "title": "深度图调试",
            "description": "按需以灰度输出光源深度纹理，核对视锥覆盖与纹理边界模式。"
        }
    ]
}

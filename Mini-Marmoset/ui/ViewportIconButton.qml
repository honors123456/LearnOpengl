import QtQuick 2.12
import QtQuick.Controls 2.5

// 视口右上角紧凑图标按钮：使用 Canvas 绘制一致线框图标，避免依赖图标字体或 emoji。
Button {
    id: control
    // 支持 "leftPanel"、"focusViewport"、"rightPanel" 三种布局控制图标。
    property string iconType: "leftPanel"
    property bool selected: false
    property string tooltipText: ""

    checkable: true
    checked: selected
    onToggled: if (checked !== selected) checked = Qt.binding(function() { return control.selected })

    implicitWidth: 32
    implicitHeight: 30
    padding: 0
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus

    Accessible.checkable: true
    Accessible.checked: selected
    Accessible.name: tooltipText
    ToolTip.visible: (hovered || activeFocus) && tooltipText.length > 0
    ToolTip.delay: 350
    ToolTip.text: tooltipText

    onSelectedChanged: iconCanvas.requestPaint()
    onHoveredChanged: iconCanvas.requestPaint()
    onDownChanged: iconCanvas.requestPaint()
    onEnabledChanged: iconCanvas.requestPaint()
    onIconTypeChanged: iconCanvas.requestPaint()

    background: Rectangle {
        radius: 3
        color: control.down ? Theme.selected : control.selected ? Theme.selected : control.hovered ? Theme.elevated : "transparent"
        border.width: control.activeFocus ? 1 : 0
        border.color: Theme.accent
    }

    contentItem: Item {
        implicitWidth: 16
        implicitHeight: 16
        Canvas {
            id: iconCanvas
            anchors.centerIn: parent
            width: 16
            height: 16
            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)

                var strokeColor = String(!control.enabled ? Theme.muted
                    : control.selected ? Theme.accent
                    : control.hovered ? Theme.text : Theme.muted)
                ctx.strokeStyle = strokeColor
                ctx.fillStyle = strokeColor
                ctx.lineWidth = 1.4
                ctx.lineCap = "square"
                ctx.lineJoin = "miter"

                if (control.iconType === "leftPanel") {
                    // 外框矩形与左侧栏分隔线；展开时填充左侧栏示意可见。
                    ctx.strokeRect(1.5, 2.5, 13, 11)
                    if (control.selected) {
                        ctx.fillRect(2, 3, 4.2, 10)
                    } else {
                        ctx.beginPath()
                        ctx.moveTo(6, 2.5)
                        ctx.lineTo(6, 13.5)
                        ctx.stroke()
                    }
                } else if (control.iconType === "rightPanel") {
                    // 外框矩形与右侧栏分隔线；展开时填充右侧栏示意可见。
                    ctx.strokeRect(1.5, 2.5, 13, 11)
                    if (control.selected) {
                        ctx.fillRect(9.8, 3, 4.2, 10)
                    } else {
                        ctx.beginPath()
                        ctx.moveTo(10, 2.5)
                        ctx.lineTo(10, 13.5)
                        ctx.stroke()
                    }
                } else if (control.iconType === "focusViewport") {
                    ctx.beginPath()
                    if (control.selected) {
                        // 已处于仅显示中间面板：四角向内折线，表示点击复原两侧面板。
                        ctx.moveTo(1.5, 5.5); ctx.lineTo(5.5, 5.5); ctx.lineTo(5.5, 1.5)
                        ctx.moveTo(14.5, 5.5); ctx.lineTo(10.5, 5.5); ctx.lineTo(10.5, 1.5)
                        ctx.moveTo(1.5, 10.5); ctx.lineTo(5.5, 10.5); ctx.lineTo(5.5, 14.5)
                        ctx.moveTo(14.5, 10.5); ctx.lineTo(10.5, 10.5); ctx.lineTo(10.5, 14.5)
                    } else {
                        // 常规视图：四角向外展开折线，表示仅显示中间面板。
                        ctx.moveTo(5.5, 2); ctx.lineTo(2, 2); ctx.lineTo(2, 5.5)
                        ctx.moveTo(10.5, 2); ctx.lineTo(14, 2); ctx.lineTo(14, 5.5)
                        ctx.moveTo(2, 10.5); ctx.lineTo(2, 14); ctx.lineTo(5.5, 14)
                        ctx.moveTo(14, 10.5); ctx.lineTo(14, 14); ctx.lineTo(10.5, 14)
                    }
                    ctx.stroke()
                }
            }
        }
    }
}

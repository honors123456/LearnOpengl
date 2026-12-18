import QtQuick 2.12
import QtQuick.Controls 2.5
import QtTest 1.2
import "../../ui" as Workbench

TestCase {
    name: "ParameterFeedback"
    when: windowShown
    visible: true
    width: 360; height: 400
    Workbench.LabModule {
        id: module
        defaults: ({ amount: 0.35 })
        parameterSpecs: [{ key: "amount", label: "Amount", from: 0.05, to: 1, step: 0.01, decimals: 2 }]
    }
    Workbench.ParameterControl {
        id: editor
        width: 300
        module: module
        spec: module.parameterSpecs[0]
    }
    function init() { module.resetParameters(); editor.validationMessage = "" }
    function test_invalidInputRestoresAndExplains() {
        var input = findChild(editor, "parameterInput_amount")
        input.text = ""
        input.commitOrRestore()
        compare(module.parameters.amount, 0.35)
        compare(input.text, "0.35")
        verify(editor.validationMessage.length > 0)
        input.text = "2"
        input.commitOrRestore()
        compare(module.parameters.amount, 0.35)
        verify(editor.validationMessage.length > 0)
    }
    function test_validBoundaryAndBinding() {
        var input = findChild(editor, "parameterInput_amount")
        input.text = "0.05"
        input.commitOrRestore()
        compare(module.parameters.amount, 0.05)
        module.setParameter("amount", 1)
        compare(input.text, "1.00")
        module.resetParameters()
        compare(input.text, "0.35")
    }
    function test_presetUpdatesValue() {
        editor.spec = { key: "amount", label: "Amount", from: 0.05, to: 1, step: 0.01, decimals: 2,
            presets: [{ label: "Half", value: 0.5 }] }
        wait(30)
        var preset = findChild(editor, "parameterPreset_amount_0")
        verify(preset !== null)
        verify(preset.visible)
        mouseClick(preset, preset.width / 2, preset.height / 2)
        compare(module.parameters.amount, 0.5)
        compare(findChild(editor, "parameterInput_amount").text, "0.50")
        editor.spec = module.parameterSpecs[0]
    }
    function test_integerEditorHidesSlider() {
        editor.spec = { key: "amount", label: "Amount", from: 0, to: 10, step: 1, decimals: 0, editor: "integer" }
        compare(findChild(editor, "parameterSlider_amount").visible, false)
        editor.spec = module.parameterSpecs[0]
    }
    function test_sliderWideHitAreaAndDrag() {
        var slider = findChild(editor, "parameterSlider_amount")
        waitForRendering(editor)
        verify(slider.height >= 40)
        mouseClick(slider, slider.width * 0.75, 4)
        verify(module.parameters.amount > 0.6)
        var handle = slider.handle
        mousePress(slider, handle.x + handle.width / 2, slider.height / 2)
        mouseMove(slider, slider.width * 0.25, slider.height / 2, 30)
        mouseRelease(slider, slider.width * 0.25, slider.height / 2)
        verify(module.parameters.amount < 0.4)
        compare(findChild(editor, "parameterInput_amount").text, module.parameters.amount.toFixed(2))
    }
}

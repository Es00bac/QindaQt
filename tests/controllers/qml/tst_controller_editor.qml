// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls as T
import QtTest
import "../../../src/apps/settings/input/qml" as Input

TestCase {
    id: test
    name: "ControllerEditor"
    width: 1000; height: 900
    visible: true
    when: windowShown
    property var editor: null
    Component { id: combinationComponent; Input.InputCombinationEditor { width: 580; bindingModel: testControllers; initialBinding: ({modifiers:["Meta"], keys:[], mouseButtons:["left"]}) } }
    Component { id: bindingComponent; Input.ControllerBindingEditor { controllerModel: testControllers } }
    Component { id: pageComponent; Input.ControllerPageEditor { controllerModel: testControllers; creating: true } }
    Component { id:pageRouteComponent; Input.InputPage { width:1000; height:900; initialDestination:"controllers"; inputSettings:({controllers:testControllers, macros:testMacros}) } }
    Component { id:coldRouteComponent; T.ApplicationWindow { width:0; height:0; visible:false; Input.InputPage { anchors.fill:parent; initialDestination:"controllers"; inputSettings:({controllers:testControllers, macros:testMacros}) } } }
    Component { id:macroRouteComponent; Input.InputMacrosSection { width:1000; inputSettings:({macros:testMacros}) } }
    Component { id:macroComponent; Input.InputMacroEditor { macroModel:testMacros } }
    Component { id:stepComponent; Input.MacroStepEditor { macroModel:testMacros } }
    function initTestCase() { failOnWarning(/.*/) }
    function cleanup() { if (editor !== null) { editor.destroy(); editor = null } }
    function test_01_metaClickCanAddAnyKeyAndSecondMouseButton() {
        editor = createTemporaryObject(combinationComponent, test)
        verify(editor !== null)
        compare(editor.value.modifiers.join(), "Meta")
        compare(editor.value.mouseButtons.join(), "left")
        editor.addKey(Qt.Key_Tab, Qt.ControlModifier)
        compare(editor.value.keys.join(), "Tab")
        verify(editor.value.modifiers.includes("Meta"))
        verify(editor.value.modifiers.includes("Ctrl"))
        editor.mouseButtons = ["left", "right"]
        compare(testControllers.bindingError(editor.value), "")
        editor.addKey(Qt.Key_Escape, 0)
        verify(editor.value.keys.includes("Esc"))
    }
    function test_02_bindingDialogSavesTextAndRetainsControllerPageAuthority() {
        const source = testControllers.buttons.find(button => button.id === "south")
        editor = createTemporaryObject(bindingComponent, test, {binding:source, controllerId:testControllers.selectedId, pageId:testControllers.currentPage.id})
        verify(editor !== null); editor.open(); editor.action = "text"
        findChild(editor,"controllerTextBlock").text = "Hello\n世界 🌎"
        waitForRendering(editor.contentItem)
        const save = findChild(editor, "controllerBindingSave")
        verify(save !== null); verify(save.enabled)
        save.clicked()
        tryCompare(testControllers, "busy", false)
        compare(testControllers.currentPage.bindings.south.text, "Hello\n世界 🌎")
        compare(testControllers.currentPage.bindings.south.action, "text")
    }
    function test_03_newProfileColorAndSwitchButtonReachAuthoritativeReadback() {
        editor = createTemporaryObject(pageComponent, test, {controllerId:testControllers.selectedId, pageId:testControllers.currentPage.id, initialName:"Work", initialColor:"#A83DFF"})
        verify(editor !== null); editor.open()
        const save = findChild(editor, "controllerProfileSave")
        verify(save.enabled); save.clicked()
        tryCompare(testControllers, "busy", false)
        compare(testControllers.pages.length, 5)
        compare(testControllers.currentPage.name, "Work")
        compare(testControllers.currentPage.color, "#A83DFF")
        compare(testControllers.pageSwitcher, "back")
        verify(testControllers.setPageSwitcher("misc1")); tryCompare(testControllers, "busy", false)
        compare(testControllers.pageSwitcher, "misc1")
        for (const page of testControllers.pages) {
            compare(page.bindings.misc1.action, "next-page")
            compare(page.bindings.back.action, "none")
        }
    }
    function test_04_staleEditorCannotWriteAnotherPage() {
        editor = createTemporaryObject(bindingComponent, test, {binding:{id:"righttrigger", label:"R2", action:"combination", modifiers:["Meta"], keys:[], mouseButtons:["left"]}, controllerId:testControllers.selectedId, pageId:"wrong-page"})
        verify(editor !== null); editor.open()
        verify(!findChild(editor,"controllerBindingSave").enabled)
    }    function test_05_macroEditorSavesReusableSequenceAndStepEditorAcceptsHolds() {
        const value = testMacros.create("copy-paste")
        editor = createTemporaryObject(macroComponent, test, {initialMacro:value, expected:""})
        verify(editor !== null); editor.open()
        compare(editor.steps.length, 3)
        editor.steps = [{kind:"text", binding:{action:"text", text:"A line\nUnicode 世界 🌎"}}]
        if (testImageDir.length > 0) { wait(80); grabImage(test.Window.window.contentItem).save(testImageDir + "/macro-editor.png") }
        const save = findChild(editor,"inputMacroSave")
        verify(save !== null); verify(save.enabled); save.clicked()
        tryCompare(testMacros,"busy",false)
        compare(testMacros.macros.length,1)
        compare(testMacros.macros[0].steps[0].binding.text,"A line\nUnicode 世界 🌎")
    }
    function test_06_stepEditorReusesTheCombinationEditor() {
        editor = createTemporaryObject(stepComponent,test,{initialStep:{kind:"press",slot:0,binding:{action:"combination",modifiers:["Meta"],keys:[],mouseButtons:["left"]}}})
        verify(editor !== null); editor.open()
        compare(editor.value.kind,"press")
        compare(editor.value.binding.modifiers.join(),"Meta")
        verify(findChild(editor,"macroStepSave").enabled)
        if (testImageDir.length > 0) { wait(80); grabImage(test.Window.window.contentItem).save(testImageDir + "/macro-step.png") }
    }
    function test_07_inputRouteNavigatesBetweenControllersAndMacros() {
        editor = createTemporaryObject(pageRouteComponent, test)
        verify(editor !== null)
        tryVerify(() => findChild(editor,"controllerActiveProfile") !== null)
        verify(findChild(editor,"controllerActiveProfile").visible)
        editor.selectDestination("macros")
        tryVerify(() => findChild(editor,"inputMacroNew") !== null)
        verify(findChild(editor,"inputMacroNew").visible)
    }
    function test_08_unavailableControllersAndMacrosStillConstructWithoutWarnings() {
        testBackend.setOnline(false)
        editor = createTemporaryObject(pageRouteComponent,test)
        verify(editor !== null)
        verify(!testControllers.available)
        editor.selectDestination("macros")
        wait(20)
        verify(!testMacros.available)
        testBackend.setOnline(true)
        tryVerify(() => testControllers.available && testMacros.available)
    }

    function test_09_coldWindowStartsAtZeroSizeWithoutDialogWarnings() {
        editor = createTemporaryObject(coldRouteComponent, null)
        verify(editor !== null)
        const activeBefore = testControllers.selected.config.activePage
        const target = testControllers.pages.find(page => page.name === "Work")
        verify(target !== undefined)
        testControllers.selectPage(target.id)
        wait(30)
        verify(findChild(editor, "controllerDeleteProfile") === null)
        editor.width = 1000; editor.height = 900; editor.visible = true
        wait(50)
        findChild(editor, "controllerDeleteProfileButton").clicked()
        tryVerify(() => findChild(editor, "controllerDeleteProfile") !== null)
        const remove = findChild(editor, "controllerDeleteProfile")
        verify(remove.width >= 320)
        remove.close()
        tryVerify(() => findChild(editor, "controllerDeleteProfile") === null)
        const count = testControllers.pages.length
        findChild(editor, "controllerDeleteProfileButton").clicked()
        tryVerify(() => findChild(editor, "controllerDeleteProfile") !== null)
        findChild(editor, "controllerDeleteProfile").accept()
        tryCompare(testControllers, "busy", false)
        compare(testControllers.pages.length, count - 1)
        compare(testControllers.selected.config.activePage, activeBefore)
    }

    function test_10_macroConfirmationIsCreatedAndDisposedOnDemand() {
        editor = createTemporaryObject(macroRouteComponent, test)
        verify(editor !== null)
        verify(findChild(editor, "inputMacroDelete") === null)
        findChild(editor, "inputMacroDeleteButton").clicked()
        tryVerify(() => findChild(editor, "inputMacroDelete") !== null)
        findChild(editor, "inputMacroDelete").close()
        tryVerify(() => findChild(editor, "inputMacroDelete") === null)
        compare(testMacros.macros.length, 1)
        findChild(editor, "inputMacroDeleteButton").clicked()
        tryVerify(() => findChild(editor, "inputMacroDelete") !== null)
        findChild(editor, "inputMacroDelete").accept()
        tryCompare(testMacros, "busy", false)
        compare(testMacros.macros.length, 0)
    }

    function test_11_photoControlOpensCategorizedGyroEditor() {
        editor = createTemporaryObject(pageRouteComponent, test)
        verify(editor !== null)
        const photo = findChild(editor, "controllerPhoto")
        tryCompare(photo, "status", Image.Ready)
        const mute = findChild(editor, "controllerMapControl_misc1")
        verify(mute !== null && mute.visible)
        waitForRendering(mute)
        mute.forceActiveFocus()
        tryCompare(mute, "activeFocus", true)
        keyClick(Qt.Key_Space)
        tryVerify(() => findChild(editor, "controllerBindingEditor")?.opened)
        const dialog = findChild(editor, "controllerBindingEditor")
        compare(dialog.title, "Configure Mute")
        findChild(dialog.contentItem, "controllerActionCategory_toggle-gyro").clicked()
        verify(findChild(dialog.contentItem, "controllerAction_hold-gyro").visible)
        if (testImageDir.length > 0)
            grabImage(test.Window.window.contentItem).save(testImageDir + "/controller-editor.png")
        findChild(dialog, "controllerBindingSave").clicked()
        tryCompare(testControllers, "busy", false)
        compare(testControllers.currentPage.bindings.misc1.action, "toggle-gyro")
        tryVerify(() => findChild(editor, "controllerBindingEditor") === null)
        if (testImageDir.length > 0) {
            findChild(editor, "inputFormViewport").contentY = 175
            wait(60)
            grabImage(test.Window.window.contentItem).save(testImageDir + "/controller-map.png")
        }
    }

    function test_12_snesOverrideKeepsTheReceiverControlId() {
        testControllers.select("pad:retro")
        editor = createTemporaryObject(pageRouteComponent, test)
        const photo = findChild(editor, "controllerPhoto")
        tryCompare(photo, "status", Image.Ready)
        verify(String(photo.source).endsWith("/xbox-360.png"))
        const picker = findChild(editor, "controllerPictureChoice")
        picker.activated(picker.indexOfValue("snes"))
        tryCompare(testControllers, "controllerPicture", "snes")
        tryCompare(photo, "status", Image.Ready)
        verify(String(photo.source).endsWith("/snes.png"))
        const control = findChild(editor, "controllerMapControl_south")
        compare(control.text, "B")
        const anchor = findChild(editor, "controllerDiagram").controls.find(entry => entry.binding.id === "south")
        mouseClick(photo, (photo.width - photo.paintedWidth) / 2 + anchor.x * photo.paintedWidth,
                   (photo.height - photo.paintedHeight) / 2 + anchor.y * photo.paintedHeight)
        tryVerify(() => findChild(editor, "controllerBindingEditor")?.opened)
        const dialog = findChild(editor, "controllerBindingEditor")
        findChild(dialog.contentItem, "controllerAction_right-click").clicked()
        findChild(dialog, "controllerBindingSave").clicked()
        tryCompare(testControllers, "busy", false)
        compare(testControllers.currentPage.bindings.south.action, "right-click")
        tryVerify(() => findChild(editor, "controllerBindingEditor") === null)
        testControllers.select("default:dualsense")
        compare(testControllers.controllerPicture, "")
        testControllers.select("pad:retro")
        compare(testControllers.controllerPicture, "snes")
        testControllers.select("default:dualsense")
    }

    function test_13_flightStickReportsEveryButtonAndHatDirection() {
        testControllers.select("pad:stick")
        editor = createTemporaryObject(pageRouteComponent, test)
        tryCompare(findChild(editor, "controllerPhoto"), "status", Image.Ready)
        const diagram = findChild(editor, "controllerDiagram")
        compare(diagram.controls.length, 24)
        for (let button = 1; button <= 16; ++button)
            verify(findChild(diagram, "controllerMapControl_button-" + button) !== null)
        const hat = findChild(diagram, "controllerMapControl_hat-1-down-left")
        verify(hat !== null)
        hat.clicked()
        tryVerify(() => findChild(editor, "controllerBindingEditor")?.opened)
        const dialog = findChild(editor, "controllerBindingEditor")
        compare(findChild(dialog.contentItem, "controllerActionCategory_toggle-gyro"), null)
        findChild(dialog.contentItem, "controllerActionCategory_left-click").clicked()
        findChild(dialog.contentItem, "controllerAction_middle-click").clicked()
        findChild(dialog, "controllerBindingSave").clicked()
        tryCompare(testControllers, "busy", false)
        compare(testControllers.currentPage.bindings["hat-1-down-left"].action, "middle-click")
        tryVerify(() => findChild(editor, "controllerBindingEditor") === null)
        testControllers.select("default:dualsense")
    }

    function test_14_eachBundledPictureLoads() {
        editor = createTemporaryObject(pageRouteComponent, test)
        const photo = findChild(editor, "controllerPhoto")
        const picker = findChild(editor, "controllerPictureChoice")
        verify(picker.count >= 13)
        for (let i = 1; i < picker.count; ++i) {
            const id = picker.valueAt(i)
            if (id === "list") continue
            picker.activated(i)
            tryCompare(testControllers, "controllerPicture", id)
            tryCompare(photo, "status", Image.Ready)
        }
        picker.activated(0)
        compare(testControllers.controllerPicture, "")
    }

    function test_15_createAndAssignMacroFromTheMap() {
        editor = createTemporaryObject(pageRouteComponent, test)
        const button = findChild(editor, "controllerMapControl_north")
        verify(button !== null)
        button.clicked()
        tryVerify(() => findChild(editor, "controllerBindingEditor")?.opened)
        const dialog = findChild(editor, "controllerBindingEditor")
        findChild(dialog.contentItem, "controllerActionCategory_macro").clicked()
        findChild(dialog.contentItem, "controllerMacroCreate").clicked()
        tryVerify(() => findChild(dialog, "inputMacroName") !== null)
        findChild(dialog, "inputMacroName").text = "Wait briefly"
        findChild(dialog, "inputMacroAddWait").clicked()
        const saveMacro = findChild(dialog, "inputMacroSave")
        verify(saveMacro.enabled)
        saveMacro.clicked()
        tryCompare(testMacros, "busy", false)
        compare(testMacros.macros.length, 1)
        const saveBinding = findChild(dialog, "controllerBindingSave")
        tryCompare(saveBinding, "enabled", true)
        saveBinding.clicked()
        tryCompare(testControllers, "busy", false)
        compare(testControllers.currentPage.bindings.north.macro, testMacros.macros[0].id)
        compare(testControllers.currentPage.bindings.north.action, "macro")
    }

    function test_16_compactMapKeepsThePhotoAndCalloutsInBounds() {
        editor = createTemporaryObject(pageRouteComponent, test, {width: 460, height: 690})
        const diagram = findChild(editor, "controllerDiagram")
        const photo = findChild(diagram, "controllerPhoto")
        tryCompare(photo, "status", Image.Ready)
        const tab = findChild(editor, "inputDestination_controllers")
        const tabs = findChild(editor, "inputDestinationList")
        verify(tab.width >= tab.implicitWidth)
        tryVerify(() => {
            const x = tab.mapToItem(tabs, 0, 0).x
            return x >= -1 && x + tab.width <= tabs.width + 1
        })
        verify(photo.paintedWidth > 0)
        verify(diagram.width <= editor.width)
        for (const control of diagram.controls) {
            const button = findChild(diagram, "controllerMapControl_" + control.binding.id)
            verify(button.x >= 0 && button.x + button.width <= diagram.width)
            verify(button.y >= 0 && button.y + button.height <= diagram.height)
        }
        if (testImageDir.length > 0) {
            waitForRendering(photo)
            const viewport = findChild(editor, "inputFormViewport")
            viewport.contentY = Math.max(0, diagram.mapToItem(viewport.contentItem, 0, 0).y - 50)
            wait(60)
            grabImage(editor).save(testImageDir + "/controller-map-compact.png")
        }
    }
}

// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import "qrc:/qindaqt/savers" as Saver
Rectangle {
    id: root
    color: "#101720"
    property var doc: studioDocument
    property bool guides: false
    property bool showTelemetry: true
    property bool onion: false
    property string artworkLayers: "all"
    property real referenceOpacity: 0
    property bool production: false
    property bool chromeVisible: true
    property bool playWhenReady: false
    readonly property bool editingText: {
        const focus=root.Window.window ? root.Window.window.activeFocusItem : null
        return !!focus && ("cursorPosition" in focus || "editText" in focus)
    }
    onChromeVisibleChanged: {
        if (!chromeVisible) { showTelemetry=true; guides=false; onion=false; referenceOpacity=0; artworkLayers="all" }
    }
    function startIfReady() {
        if (playWhenReady && frame.assetsReady) { playWhenReady=false; doc.playing=true }
    }
    onPlayWhenReadyChanged: startIfReady()
    Component.onCompleted: studioArtwork.select(doc.score.shot.scene,doc.score.shot.layout || "")
    Connections { target: root.doc.score
        function onFrameChanged() { studioArtwork.select(root.doc.score.shot.scene,root.doc.score.shot.layout || "") }
    }
    Connections { target: root.doc
        function onChanged() { if (root.doc.playing) productionPanel.previewSeconds=-1 }
    }
    ColumnLayout {
        anchors.fill: parent; anchors.margins: root.chromeVisible ? 14 : 0; spacing: root.chromeVisible ? 10 : 0
        RowLayout {
            visible: root.chromeVisible
            Label { text: "SAVER STUDIO"; color: "#7dd8cb"; font.letterSpacing: 3; font.bold: true }
            Label { text: root.doc.score.shot.id + "  /  " + root.doc.score.shot.name; color: "#e5e9e4"; Layout.fillWidth: true }
            CheckBox { text: "Rig guides"; checked: root.guides; onToggled: root.guides = checked }
            CheckBox { text: "Telemetry"; checked: root.showTelemetry; onToggled: root.showTelemetry = checked }
            CheckBox { text: "Onion skin"; checked: root.onion; onToggled: { root.doc.playing = false; root.onion = checked } }
            ComboBox {
                objectName: "artworkLayerInspection"
                model: ["Composite", "Environment", "People"]
                currentIndex: ["all","environment","people"].indexOf(root.artworkLayers)
                onActivated: { root.doc.playing=false; root.artworkLayers=["all","environment","people"][currentIndex] }
                Accessible.name: "Inspect artwork layers"
            }
            CheckBox { text: "Reference"; checked: root.referenceOpacity>0; enabled: studioReference.toString().length > 0; onToggled: root.referenceOpacity = checked ? 0.5 : 0 }
            Button { text: root.doc.modified ? "Save score *" : "Saved"; enabled: root.doc.modified; onClicked: root.doc.save() }
            Button { text: "Drawings"; checkable: true; checked: root.production; visible: studioArtwork.available; onToggled: root.production=checked }
            Button { text: "Preview"; onClicked: { root.chromeVisible=false; root.playWhenReady=true; root.Window.window.showFullScreen() } }
        }
        RowLayout {
            Layout.fillWidth: true; Layout.fillHeight: true
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 300; color: "#050a10"; clip: true
            Item {
                id: frame
                readonly property bool assetsReady: scene.status === Loader.Ready
                    && (!("assetsReady" in scene.item) || scene.item.assetsReady)
                readonly property bool sceneFailed: scene.status === Loader.Error
                readonly property string assetStatus: scene.item && "assetStatus" in scene.item ? scene.item.assetStatus : "Scene has not declared asset diagnostics"
                onAssetsReadyChanged: root.startIfReady()
                objectName: "animationFrame"
                anchors.centerIn: parent
                width: Math.min(parent.width, parent.height * 16 / 9); height: width * 9 / 16
                Loader {
                    id: scene
                    anchors.fill: parent; source: studioEnvironment.scene
                    onLoaded: {
                        item.seconds = Qt.binding(function() { return root.doc.seconds })
                        item.reducedMotion = false
                        item.configuration = ({quality: "smooth", hudDensity: "compact", setting: "cycle", rain: true})
                        if ("scoreOverride" in item) item.scoreOverride = root.doc.score
                        if ("catalogueOverride" in item) item.catalogueOverride = Qt.binding(function() { return studioArtwork.available ? studioArtwork.assets : null })
                        if ("performancePreviewSeconds" in item) item.performancePreviewSeconds = Qt.binding(function() { return root.production ? productionPanel.previewSeconds : -1 })
                        if ("showGuides" in item) item.showGuides = Qt.binding(function() { return root.guides })
                        if ("artworkLayers" in item) item.artworkLayers = Qt.binding(function() { return root.artworkLayers })
                        else if (root.artworkLayers!=="all") throw new Error("This scene does not expose artwork layer inspection")
                        if ("telemetryReadings" in item) item.telemetryReadings = Qt.binding(function() { return studioEnvironment.telemetry.readings })
                        if ("displayReadings" in item) item.displayReadings = Qt.binding(function() { return saverDisplay.readings })
                        if ("telemetryFresh" in item) item.telemetryFresh = Qt.binding(function() { return studioEnvironment.telemetry.fresh })
                        if ("telemetryAgeMilliseconds" in item) item.telemetryAgeMilliseconds = Qt.binding(function() { return studioEnvironment.telemetry.sampleAgeMilliseconds })
                        if ("telemetryPreviewVisible" in item) item.telemetryPreviewVisible = Qt.binding(function() { return root.showTelemetry })
                    }
                }
                Saver.TelemetryPanel {
                    readonly property var instrument: scene.item && "telemetryMount" in scene.item ? scene.item.telemetryMount : frame
                    parent: instrument
                    embedded: parent !== frame
                    visible: root.showTelemetry && !(scene.item && "telemetryEmbedded" in scene.item && scene.item.telemetryEmbedded)
                    anchors.left: parent.left; anchors.bottom: embedded ? undefined : parent.bottom
                    anchors.top: embedded ? parent.top : undefined; anchors.margins: embedded ? 0 : 20
                    width: embedded ? parent.width : Math.min(460, frame.width * 0.42); compact: false
                    readings: studioEnvironment.telemetry.readings; fresh: studioEnvironment.telemetry.fresh
                    sampleAgeMilliseconds: studioEnvironment.telemetry.sampleAgeMilliseconds
                    display: saverDisplay.readings
                }
                Repeater {
                    model: root.onion ? [root.doc.previousScore,root.doc.followingScore] : []
                    delegate: Loader {
                        required property var modelData
                        anchors.fill: parent; source: studioEnvironment.scene; opacity: 0.24
                        onLoaded: {
                            item.scoreOverride = modelData
                            item.reducedMotion = false
                            if ("onionSkin" in item) item.onionSkin = true
                        }
                    }
                }
                Image { anchors.fill: parent; source: studioReference; fillMode: Image.PreserveAspectFit; opacity: root.referenceOpacity; asynchronous: true }
                Rectangle { anchors.fill: parent; color: "transparent"; border.width: root.chromeVisible ? 1 : 0; border.color: "#43525c" }
            }
        }
            Rectangle {
                visible: root.chromeVisible && root.production && studioArtwork.available
                color: "#18212b"; Layout.preferredWidth: 410; Layout.fillHeight: true
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 10
                    ProductionPanel { id: productionPanel; artwork: studioArtwork; trackNames: root.doc.tracks; Layout.fillWidth: true; Layout.fillHeight: true
                        onPreviewSecondsChanged: { if (previewSeconds>=0) root.doc.playing=false }
                    }
                    Label {
                        text: scene.item && "performancePreviewError" in scene.item ? scene.item.performancePreviewError : ""
                        visible: text.length>0; color: "#f2a597"; wrapMode: Text.Wrap; Layout.fillWidth: true
                    }
                    Label { text: studioArtwork.error; color: "#f2a597"; wrapMode: Text.Wrap; Layout.fillWidth: true; visible: text.length>0 }
                    Button {
                        text: studioArtwork.busy ? "Validating artwork…" : studioArtwork.modified ? "Validate and save artwork *" : "Artwork saved"
                        enabled: studioArtwork.modified && !studioArtwork.busy; Layout.fillWidth: true
                        onClicked: { if (!root.doc.modified || root.doc.save()) studioArtwork.save() }
                    }
                }
            }
        }
        RowLayout {
            visible: root.chromeVisible
            Button { text: root.doc.playing ? "Pause" : "Play"; onClicked: root.doc.playing = !root.doc.playing }
            Button { text: "−1 cel"; onClicked: root.doc.step(-1) }
            Button { text: "+1 cel"; onClicked: root.doc.step(1) }
            Slider { id: scrub; Layout.fillWidth: true; from: 0; to: root.doc.score.duration; value: root.doc.seconds % Math.max(0.01, to); onMoved: root.doc.seek(value) }
            Label { text: root.doc.seconds.toFixed(3) + " s"; color: "#d0ddd8"; Layout.preferredWidth: 90 }
        }
        RowLayout {
            visible: root.chromeVisible
            ComboBox { id: shots; Layout.preferredWidth: 330; model: root.doc.shots; currentIndex: root.doc.score.shotIndex; onActivated: root.doc.selectShot(currentIndex) }
            ComboBox { id: track; Layout.fillWidth: true; model: root.doc.tracks; editable: true }
            TextField { id: value; Layout.preferredWidth: 100
                text: { root.doc.score.pose; return root.doc.value(track.editText.trim()).toFixed(3) }
                selectByMouse: true; onActiveFocusChanged: { if (activeFocus) root.doc.playing=false } }
            ComboBox { id: motionClock; model: ["cel","continuous"]; Layout.preferredWidth: 105
                currentIndex: { root.doc.tracks; return root.doc.trackClock(track.editText.trim())==="continuous" ? 1 : 0 } }
            ComboBox { id: easing; model: ["smooth", "linear", "hold", "in", "out"]; Layout.preferredWidth: 105 }
            Button { text: "Set key"; onClicked: root.doc.key(track.editText.trim(), Number(value.text), easing.currentText,motionClock.currentText) }
            Button { text: "Delete key"; onClicked: root.doc.removeKey(track.editText.trim()) }
            Button { text: "JSON"; onClicked: { json.text = root.doc.text; editor.open() } }
        }
        Label { visible: root.chromeVisible; text: root.doc.error || "Space: play/pause · Left/Right: one drawn cel · F11: clean preview · Changes remain in memory until saved."; color: root.doc.error ? "#f2a597" : "#9aafa9"; Layout.fillWidth: true; wrapMode: Text.Wrap }
    }
    // AGENT-GUARD: transport shortcuts must yield to editable track/JSON fields.
    Shortcut { sequence: "Space"; enabled: !root.editingText; onActivated: root.doc.playing = !root.doc.playing }
    Shortcut { sequence: "Left"; enabled: !root.editingText; onActivated: root.doc.step(-1) }
    Shortcut { sequence: "Right"; enabled: !root.editingText; onActivated: root.doc.step(1) }
    Shortcut { sequences: [StandardKey.Save]; onActivated: root.doc.save() }
    Shortcut { sequence: "F11"; onActivated: {
        root.chromeVisible=!root.chromeVisible
        if (root.chromeVisible) root.Window.window.showNormal(); else root.Window.window.showFullScreen()
    } }
    Shortcut { sequence: "Escape"; enabled: !root.chromeVisible; onActivated: { root.doc.playing=false; root.chromeVisible=true; root.Window.window.showNormal() } }
    Dialog {
        id: editor; title: "Animation score · validated local JSON"; anchors.centerIn: parent
        width: Math.min(1000, root.width - 40); height: root.height - 80; modal: true
        ColumnLayout {
            anchors.fill: parent
            ScrollView { Layout.fillWidth: true; Layout.fillHeight: true
                TextArea { id: json; font.family: "monospace"; font.pixelSize: 12; selectByMouse: true; wrapMode: TextEdit.NoWrap }
            }
            Label { text: root.doc.error; color: "#f2a597"; wrapMode: Text.Wrap; Layout.fillWidth: true }
            RowLayout { Button { text: "Validate and preview"; onClicked: { if (root.doc.replaceText(json.text)) editor.close() } }
                Button { text: "Cancel"; onClicked: editor.close() }
            }
        }
    }
}

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

ApplicationWindow {
    id: win
    width: 300
    height: 408
    minimumWidth: width
    maximumWidth: width
    minimumHeight: height
    maximumHeight: height
    visible: false
    flags: Qt.Window | Qt.FramelessWindowHint
    color: "transparent"
    title: "EyeHealth"

    palette.toolTipBase: Theme.surface
    palette.toolTipText: Theme.text

    property bool miniShown: false
    readonly property bool anyVisible: win.visible || win.miniShown

    Component.onCompleted: {
        if (App.showMainOnLoad) showApp()
        App.setMainWindowVisible(anyVisible)
    }

    // Tray click: first brings back the last used view, then switches from mini to the panel.
    function showApp() {
        if (App.settings.miniMode && App.settings.firstRunDone && !miniShown)
            miniShown = true
        else
            showPanel()
    }
    function showMini() {
        App.settings.miniMode = true
        miniShown = true
        win.hide()
    }
    function showPanel() {
        App.settings.miniMode = false
        if (win.visibility === Window.Minimized)
            win.showNormal()
        else
            win.show()
        win.raise()
        win.requestActivate()
        miniShown = false
    }

    onClosing: close => {
        if (App.quitting) return
        close.accepted = false
        win.hide()
    }

    onAnyVisibleChanged: if (!App.quitting) App.setMainWindowVisible(anyVisible)
    onVisibleChanged: {
        if (App.quitting) return
        if (!visible)
            App.releaseWindowResources(win)
    }

    Connections {
        target: App
        function onShowWindowRequested() { win.showApp() }
    }

    Loader {
        active: win.miniShown
        sourceComponent: MiniWindow { onExpandRequested: win.showPanel() }
    }

    Loader {
        id: contentLoader
        anchors.fill: parent
        active: win.visible
        sourceComponent: mainContentComp
    }

    Component {
        id: mainContentComp
        Rectangle {
            anchors.fill: parent
            radius: 12
            color: Theme.bg
            border.color: Theme.border
            border.width: 1

            // ---- title bar ----
            Item {
                id: titleBar
                width: parent.width
                height: 36
                DragHandler {
                    target: null
                    onActiveChanged: if (active) win.startSystemMove()
                }
                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 12
                    spacing: 6
                    Image {
                        source: "qrc:/icons/eye.png"
                        width: 16; height: 16
                        sourceSize: Qt.size(32, 32)
                        mipmap: true
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: "EyeHealth"
                        color: Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
                Row {
                    anchors.right: parent.right
                    anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    IconButton {
                        visible: App.settings.firstRunDone
                        glyph: "\uE73F"
                        label: qsTr("Mini mode")
                        onClicked: win.showMini()
                    }
                    IconButton {
                        glyph: "\uE921"
                        glyphSize: 10
                        label: qsTr("Minimize")
                        onClicked: win.showMinimized()
                    }
                    IconButton {
                        glyph: "\uE8BB"
                        glyphSize: 10
                        label: qsTr("Hide to tray")
                        onClicked: win.hide()
                    }
                }
            }

            StackView {
                id: stack
                anchors.top: titleBar.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 14
                anchors.topMargin: 0
                initialItem: App.settings.firstRunDone ? homeComp : wizardComp
                pushEnter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 } }
                pushExit:  Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 150 } }
                popEnter:  Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 } }
                popExit:   Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 150 } }
                Component.onCompleted: if (App.testView !== "") stack.push(App.testView + ".qml")
            }
            Component { id: homeComp; HomeView { stackRef: stack } }
            Component { id: wizardComp; FirstRunWizard { stackRef: stack; homeComponent: homeComp } }
        }
    }

    // Lazily instantiate one break overlay per screen only while a break is active.
    Instantiator {
        active: App.onBreak
        // qmllint disable missing-property
        model: Qt.application.screens
        // qmllint enable missing-property
        delegate: BreakOverlay {
            required property var modelData
            required property int index
            targetScreen: modelData
            primary: index === 0
        }
    }

    // Blink and water reminders.
    Loader {
        active: App.reminder !== ""
        source: "ReminderToast.qml"
    }

    // Lazily show non-intrusive toast 15s before a break.
    Loader {
        active: App.preBreakWarning
        source: "PreBreakToast.qml"
    }
}

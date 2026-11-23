pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

ApplicationWindow {
    id: win
    width: 380
    height: 600
    minimumWidth: 380
    minimumHeight: 600
    visible: App.showMainOnLoad
    flags: Qt.Window | Qt.FramelessWindowHint
    color: "transparent"
    title: "EyeHealth"

    Component.onCompleted: App.setMainWindowVisible(visible)

    function showApp() {
        if (win.visibility === Window.Minimized)
            win.showNormal()
        else
            win.show()
        win.raise()
        win.requestActivate()
    }

    onClosing: close => {
        if (App.quitting) return
        close.accepted = false
        win.hide()
    }

    onVisibleChanged: {
        if (App.quitting) return
        App.setMainWindowVisible(visible)
        if (!visible)
            App.releaseWindowResources(win)
    }

    Connections {
        target: App
        function onShowWindowRequested() { win.showApp() }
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
                height: 42
                DragHandler {
                    target: null
                    onActiveChanged: if (active) win.startSystemMove()
                }
                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 14
                    spacing: 8
                    Image {
                        source: "qrc:/icons/eye.png"
                        width: 18; height: 18
                        sourceSize: Qt.size(36, 36)
                        mipmap: true
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: "EyeHealth"
                        color: Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
                Row {
                    anchors.right: parent.right
                    anchors.top: parent.top
                    Repeater {
                        model: [
                            { glyph: "—", close: false },
                            { glyph: "✕", close: true }
                        ]
                        Rectangle {
                            id: winBtn
                            required property var modelData
                            width: 40
                            height: 42
                            color: btnHover.hovered ? Theme.surfaceHover : "transparent"
                            topRightRadius: modelData.close ? 12 : 0
                            Text {
                                anchors.centerIn: parent
                                text: winBtn.modelData.glyph
                                color: Theme.textDim
                                font.pixelSize: 12
                            }
                            HoverHandler { id: btnHover }
                            TapHandler {
                                onTapped: winBtn.modelData.close ? win.hide() : win.showMinimized()
                            }
                        }
                    }
                }
            }

            StackView {
                id: stack
                anchors.top: titleBar.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 20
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
            targetScreen: modelData
        }
    }

    // Lazily show non-intrusive toast 15s before a break.
    Loader {
        active: App.preBreakWarning
        source: "PreBreakToast.qml"
    }
}

import QtQuick
import EyeHealth

// Small always-on-top counter. Drag to move, double click to go back to the panel.
Window {
    id: mini
    signal expandRequested()
    // Stay out of the way of games, videos and presentations.
    property bool covered: false

    width: 186 + 2 * shift.reach
    height: 42 + 2 * shift.reach
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool | Qt.WindowDoesNotAcceptFocus
    color: "transparent"
    title: "EyeHealth"
    transientParent: null   // must be able to show while the main window is hidden
    visible: false

    Component.onCompleted: {
        const pos = App.visiblePosition(App.settings.miniPosition, Qt.size(width, height), 16)
        x = pos.x
        y = pos.y
        visible = Qt.binding(() => !mini.covered)
    }

    Timer {
        interval: 2000
        repeat: true
        running: true
        onTriggered: mini.covered = App.fullscreenAppActive()
    }
    Timer {
        id: savePosition
        interval: 400
        onTriggered: App.settings.miniPosition = Qt.point(mini.x, mini.y)
    }

    PixelShift { id: shift }

    Rectangle {
        x: shift.dx
        y: shift.dy
        width: 186
        height: 42
        radius: 10
        color: Theme.bg
        border.color: Theme.border

        DragHandler {
            target: null
            onActiveChanged: {
                if (active) mini.startSystemMove()
            }
        }
        TapHandler { onDoubleTapped: mini.expandRequested() }

        CircularTimer {
            id: ring
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            size: 22
            thickness: 3
            progress: App.progress
        }
        Text {
            anchors.left: ring.right
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: App.formatTime(App.remainingSeconds)
            color: App.paused || App.offHours ? Theme.textDim : Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 17
        }
        Row {
            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            IconButton {
                width: 26
                glyph: App.paused ? "\uE768" : "\uE769"
                label: App.paused ? qsTr("Resume") : qsTr("Pause")
                onClicked: App.togglePause()
            }
            IconButton {
                width: 26
                glyph: "\uE7B3"
                glyphSize: 14
                label: qsTr("Break now")
                enabled: App.canBreakNow
                onClicked: App.breakNow()
            }
            IconButton {
                width: 26
                glyph: "\uE740"
                label: qsTr("Open panel")
                onClicked: mini.expandRequested()
            }
        }
    }

    onXChanged: if (visible) savePosition.restart()
    onYChanged: if (visible) savePosition.restart()
}

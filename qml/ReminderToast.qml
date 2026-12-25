import QtQuick
import EyeHealth

// Blink or water reminder. Goes away by itself (AppController) or with a click.
Window {
    id: toast
    // Kept here because App.reminder is already empty while this window is being closed.
    property string kind: ""

    width: 232
    height: 56
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool | Qt.WindowDoesNotAcceptFocus
    color: "transparent"
    title: "EyeHealth"
    transientParent: null   // must be able to show while the main window is hidden
    visible: false

    Component.onCompleted: {
        kind = App.reminder
        const pos = App.cornerPosition(Qt.size(width, height), 16)
        x = pos.x
        y = pos.y
        visible = true
        fadeIn.start()
    }

    Rectangle {
        id: card
        anchors.fill: parent
        radius: 10
        color: Theme.bg
        border.color: Theme.border
        opacity: 0
        NumberAnimation { id: fadeIn; target: card; property: "opacity"; from: 0; to: 1; duration: 220 }

        TapHandler { onTapped: App.dismissReminder() }

        BlinkingEye {
            visible: toast.kind === "blink"
            running: visible
            x: 14
            anchors.verticalCenter: parent.verticalCenter
            width: 38
        }
        // Water drop: a square with one sharp corner, turned by 45 degrees.
        Rectangle {
            visible: toast.kind === "water"
            x: 22
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: 3
            width: 20; height: 20; radius: 10
            topLeftRadius: 1
            rotation: 45
            color: Theme.outlined ? "transparent" : Theme.accent
            border.color: Theme.accent
            border.width: 2
        }
        Column {
            x: 64
            width: parent.width - x - 10
            anchors.verticalCenter: parent.verticalCenter
            Text {
                width: parent.width
                text: toast.kind === "water" ? qsTr("Time for some water") : qsTr("Blink a few times")
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 12
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: toast.kind === "water" ? qsTr("A few sips are enough.") : qsTr("Slowly and completely.")
                color: Theme.textDim
                font.family: Theme.fontFamily
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }
    }
}

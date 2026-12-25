import QtQuick
import QtQuick.Layouts
import EyeHealth

Window {
    id: toast
    width: 250
    height: 84
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool | Qt.WindowDoesNotAcceptFocus
    color: "transparent"
    visible: false
    transientParent: null   // must be able to show while the main window is hidden

    Component.onCompleted: {
        const pos = App.cornerPosition(Qt.size(width, height), 16)
        x = pos.x
        y = pos.y
        visible = true
        fadeIn.restart()
    }

    Rectangle {
        id: card
        anchors.fill: parent
        radius: 10
        color: Theme.bg
        border.color: Theme.border
        border.width: 1
        opacity: 0
        NumberAnimation { id: fadeIn; target: card; property: "opacity"; from: 0; to: 1; duration: 220 }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: qsTr("Break starting in %1s").arg(App.remainingSeconds)
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                GhostButton {
                    Layout.fillWidth: true
                    padding: 6
                    text: qsTr("+5 minutes")
                    onClicked: App.postponeBreak()
                }
                AccentButton {
                    Layout.fillWidth: true
                    padding: 6
                    text: qsTr("Break now")
                    onClicked: App.breakNow()
                }
            }
        }
    }
}

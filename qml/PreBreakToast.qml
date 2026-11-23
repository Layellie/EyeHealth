import QtQuick
import QtQuick.Layouts
import EyeHealth

Window {
    id: toast
    width: 270
    height: 92
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool | Qt.WindowDoesNotAcceptFocus
    color: "transparent"
    visible: false

    Component.onCompleted: {
        x = Screen.desktopAvailableWidth - width - 16
        y = Screen.desktopAvailableHeight - height - 16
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
        NumberAnimation { id: fadeIn; target: card; property: "opacity"; from: 0; to: 0.96; duration: 220 }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: qsTr("Break starting in %1s").arg(App.remainingSeconds)
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 13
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

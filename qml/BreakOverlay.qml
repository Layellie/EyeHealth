import QtQuick
import EyeHealth

Window {
    id: overlay
    property var targetScreen

    screen: targetScreen
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    color: "transparent"
    visible: false

    Component.onCompleted: {
        if (targetScreen) {
            x = targetScreen.virtualX
            y = targetScreen.virtualY
            width = targetScreen.width
            height = targetScreen.height
        }
        tip.pick()
        visible = true
        fade.restart()
    }

    onClosing: close => {
        if (App.quitting) return
        close.accepted = false
        if (!App.settings.strictMode)
            App.skipBreak()
    }

    Shortcut {
        sequence: "Escape"
        enabled: !App.settings.strictMode
        onActivated: App.skipBreak()
    }
    Shortcut {
        sequence: "P"
        enabled: !App.settings.strictMode
        onActivated: App.postponeBreak()
    }

    Rectangle {
        id: sheet
        anchors.fill: parent
        color: Theme.bg
        opacity: 0
        NumberAnimation { id: fade; target: sheet; property: "opacity"; from: 0; to: 0.96; duration: 450 }

        Column {
            anchors.centerIn: parent
            spacing: 18
            width: Math.min(560, overlay.width - 80)

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: App.formatTime(App.remainingSeconds)
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 96
                font.weight: Font.Light
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Look at something about 20 feet (6 meters) away.")
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 20
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                width: parent.width
            }
            Text {
                id: tip
                property int tipIndex: 0
                property var tips: [
                    qsTr("Blink slowly 10 times to refresh your tear film."),
                    qsTr("Roll your eyes gently in a full circle, both directions."),
                    qsTr("Focus on your fingertip, then on the farthest object you can see."),
                    qsTr("Close your eyes tightly for two seconds, then relax them."),
                    qsTr("Stand up and stretch — your back needs breaks too.")
                ]
                function pick() { tipIndex = Math.floor(Math.random() * tips.length) }
                text: tips[tipIndex]
                anchors.horizontalCenter: parent.horizontalCenter
                color: Theme.textDim
                font.family: Theme.fontFamily
                font.pixelSize: 14
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                width: parent.width
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !App.settings.strictMode
                spacing: 12
                topPadding: 14
                GhostButton { text: qsTr("Skip break"); onClicked: App.skipBreak() }
                GhostButton { text: qsTr("+5 minutes"); onClicked: App.postponeBreak() }
            }
        }
    }
}

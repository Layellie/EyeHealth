import QtQuick
import EyeHealth

Window {
    id: overlay
    property var targetScreen
    property bool primary: true

    // Exercises run on one screen only: 20 seconds each, one after another in a long break,
    // a single random one in a short break.
    property int startSeconds: 0
    property int firstExercise: 0
    readonly property int exerciseIndex: Math.floor(Math.max(0, startSeconds - App.remainingSeconds) / 20)
    readonly property bool exercising: primary
        && (App.longBreak ? App.settings.exerciseMode !== 0 && exerciseIndex < exercise.kinds.length
                          : App.settings.exerciseMode === 2)

    screen: targetScreen
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    color: "transparent"
    visible: false
    transientParent: null   // must be able to show while the main window is hidden

    Component.onCompleted: {
        if (targetScreen) {
            x = targetScreen.virtualX
            y = targetScreen.virtualY
            width = targetScreen.width
            height = targetScreen.height
        }
        tip.pick()
        startSeconds = App.remainingSeconds
        firstExercise = Math.floor(Math.random() * exercise.kinds.length)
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
        NumberAnimation { id: fade; target: sheet; property: "opacity"; from: 0; to: Theme.overlayOpacity; duration: 450 }

        PixelShift {
            id: shift
            reach: 6
            interval: 60000
        }

        Column {
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: shift.dx - shift.reach
            anchors.verticalCenterOffset: shift.dy - shift.reach
            spacing: 16
            width: Math.min(560, overlay.width - 80)

            EyeExercise {
                id: exercise
                visible: overlay.exercising
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(1200, overlay.width * 0.7)
                height: overlay.height * 0.42
                kind: !overlay.exercising ? ""
                    : kinds[App.longBreak ? overlay.exerciseIndex : overlay.firstExercise]
            }
            CircularTimer {
                visible: !overlay.exercising
                anchors.horizontalCenter: parent.horizontalCenter
                size: 260
                thickness: 6
                timeSize: 72
                progress: App.progress
                timeText: App.formatTime(App.remainingSeconds)
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: overlay.exercising ? exercise.instruction
                    : App.longBreak ? qsTr("Long break. Step away from the screen for a while.")
                                    : qsTr("Look at something about 20 feet (6 meters) away.")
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
                text: overlay.exercising ? App.formatTime(App.remainingSeconds) : tips[tipIndex]
                anchors.horizontalCenter: parent.horizontalCenter
                color: Theme.textDim
                font.family: Theme.fontFamily
                font.pixelSize: overlay.exercising ? 24 : 14
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                width: parent.width
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !App.settings.strictMode
                spacing: 12
                topPadding: 14
                GhostButton { text: qsTr("Skip break") + "  (Esc)"; onClicked: App.skipBreak() }
                GhostButton { text: qsTr("+5 minutes") + "  (P)"; onClicked: App.postponeBreak() }
            }
        }
    }
}

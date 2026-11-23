import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

Item {
    id: root
    property StackView stackRef
    readonly property bool activeUi: root.visible
                                     && root.Window.window !== null
                                     && root.Window.window.visible
                                     && root.Window.window.visibility !== Window.Minimized

    ColumnLayout {
        anchors.fill: parent
        spacing: 18

        CircularTimer {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 8
            progress: root.activeUi ? App.progress : 0
            timeText: root.activeUi ? App.formatTime(App.remainingSeconds) : ""
            captionText: App.onBreak ? qsTr("Break — look far away")
                        : App.paused ? qsTr("Paused")
                        : App.suppressed ? qsTr("Waiting for fullscreen app")
                        : qsTr("Until next break")
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            visible: App.settings.completedBreaksToday > 0
            text: qsTr("Today: %1 breaks completed").arg(App.settings.completedBreaksToday)
            color: Theme.textDim
            font.family: Theme.fontFamily
            font.pixelSize: 11
        }

        DurationPicker {
            Layout.fillWidth: true
            label: qsTr("WORK DURATION")
            presets: [
                { text: qsTr("10 min"), value: 10 }, { text: qsTr("20 min"), value: 20 },
                { text: qsTr("30 min"), value: 30 }, { text: qsTr("45 min"), value: 45 },
                { text: qsTr("60 min"), value: 60 }
            ]
            currentValue: App.settings.workMinutes
            customUnitSuffix: qsTr("minutes")
            customMax: 240
            onPicked: v => App.settings.workMinutes = v
        }

        DurationPicker {
            Layout.fillWidth: true
            label: qsTr("BREAK DURATION")
            presets: [
                { text: qsTr("20 sec"), value: 20 }, { text: qsTr("1 min"), value: 60 },
                { text: qsTr("5 min"), value: 300 }
            ]
            currentValue: App.settings.breakSeconds
            customUnitSuffix: qsTr("seconds")
            customMax: 1800
            onPicked: v => App.settings.breakSeconds = v
        }

        Item { Layout.fillHeight: true }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            AccentButton {
                Layout.fillWidth: true
                text: App.paused ? qsTr("Resume") : qsTr("Pause")
                onClicked: App.togglePause()
            }
            GhostButton {
                Layout.fillWidth: true
                text: qsTr("Break now")
                onClicked: App.breakNow()
            }
            GhostButton {
                text: "⚙"
                onClicked: root.stackRef.push("SettingsView.qml")
            }
        }
    }
}

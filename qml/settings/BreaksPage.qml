import QtQuick
import QtQuick.Layouts
import EyeHealth

SubPage {
    id: root
    title: qsTr("Breaks")

    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Show notice 15s before break")
        checked: App.settings.preBreakNoticeEnabled
        onToggled: App.settings.preBreakNoticeEnabled = checked
    }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Strict mode (no skip during breaks)")
        checked: App.settings.strictMode
        onToggled: App.settings.strictMode = checked
    }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Reset timer after %1 min away").arg(App.settings.idleThresholdMinutes)
        checked: App.settings.idleResetEnabled
        onToggled: App.settings.idleResetEnabled = checked
    }

    Divider {}

    SectionLabel { text: qsTr("SOUND") }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Chime when a break starts")
        checked: App.settings.chimeEnabled
        onToggled: App.settings.chimeEnabled = checked
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 6
        GhostButton {
            Layout.fillWidth: true
            text: App.settings.chimeFile === "" ? qsTr("Choose a WAV file…")
                                                : App.settings.chimeFile.split("/").pop()
            onClicked: App.chooseChimeFile()
        }
        IconButton {
            Layout.preferredWidth: 32
            Layout.preferredHeight: 32
            bordered: true
            glyph: "\uE768"
            label: qsTr("Listen")
            onClicked: App.playChime()
        }
        IconButton {
            Layout.preferredWidth: 32
            Layout.preferredHeight: 32
            visible: App.settings.chimeFile !== ""
            bordered: true
            glyph: "\uE711"
            label: qsTr("Use the built-in sound")
            onClicked: App.settings.chimeFile = ""
        }
    }

    Divider {}

    SectionLabel { text: qsTr("LONG BREAK") }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Long break every few breaks")
        checked: App.settings.longBreakEnabled
        onToggled: App.settings.longBreakEnabled = checked
    }
    StepperRow {
        Layout.fillWidth: true
        visible: App.settings.longBreakEnabled
        label: qsTr("Short breaks before it")
        unit: "count"
        to: 12
        steps: [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]
        value: App.settings.longBreakEvery
        onPicked: v => App.settings.longBreakEvery = v
    }
    StepperRow {
        Layout.fillWidth: true
        visible: App.settings.longBreakEnabled
        label: qsTr("Long break length")
        to: 60
        steps: [3, 5, 10, 15, 20, 30, 45, 60]
        value: App.settings.longBreakMinutes
        onPicked: v => App.settings.longBreakMinutes = v
    }

    Divider {}

    SectionLabel { text: qsTr("ANIMATED EYE EXERCISES") }
    PillSelector {
        Layout.fillWidth: true
        model: [
            { text: qsTr("Off"), value: 0 },
            { text: qsTr("Long breaks"), value: 1 },
            { text: qsTr("All breaks"), value: 2 }
        ]
        currentValue: App.settings.exerciseMode
        onPicked: v => App.settings.exerciseMode = v
    }
    Hint {
        text: App.settings.exerciseMode === 0 ? qsTr("Breaks only ask you to look far away.")
            : App.settings.exerciseMode === 1 ? qsTr("A one-minute round of three exercises opens every long break. Short breaks stay for looking far away.")
            : qsTr("Short breaks get one exercise, long breaks a round of three.")
    }
}

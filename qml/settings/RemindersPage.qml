import QtQuick
import QtQuick.Layouts
import EyeHealth

SubPage {
    id: root
    title: qsTr("Small reminders")

    Hint { text: qsTr("A small card in the corner that goes away by itself. It never takes the focus.") }

    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Remind me to blink")
        checked: App.settings.blinkEnabled
        onToggled: App.settings.blinkEnabled = checked
    }
    StepperRow {
        Layout.fillWidth: true
        visible: App.settings.blinkEnabled
        label: qsTr("Every")
        to: 120
        steps: [2, 5, 10, 15, 20, 30, 45, 60, 90, 120]
        value: App.settings.blinkMinutes
        onPicked: v => App.settings.blinkMinutes = v
    }

    Divider {}

    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Remind me to drink water")
        checked: App.settings.waterEnabled
        onToggled: App.settings.waterEnabled = checked
    }
    StepperRow {
        Layout.fillWidth: true
        visible: App.settings.waterEnabled
        label: qsTr("Every")
        from: 5
        to: 240
        steps: [15, 30, 45, 60, 90, 120, 180, 240]
        value: App.settings.waterMinutes
        onPicked: v => App.settings.waterMinutes = v
    }

    Hint {
        visible: App.settings.blinkEnabled || App.settings.waterEnabled
        text: qsTr("Only working time counts. A reminder waits during calls and fullscreen apps, just like breaks.")
    }
}

import QtQuick
import QtQuick.Layouts
import EyeHealth

SubPage {
    id: root
    title: qsTr("When to remind")

    SectionLabel { text: qsTr("WORKING HOURS") }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Only remind during working hours")
        checked: App.settings.workHoursEnabled
        onToggled: App.settings.workHoursEnabled = checked
    }
    DayPicker {
        Layout.fillWidth: true
        visible: App.settings.workHoursEnabled
        days: App.settings.workDays
        onPicked: days => App.settings.workDays = days
    }
    StepperRow {
        Layout.fillWidth: true
        visible: App.settings.workHoursEnabled
        label: qsTr("From")
        unit: "time"
        from: 0
        to: 1439
        value: App.settings.workDayStart
        onPicked: v => App.settings.workDayStart = v
    }
    StepperRow {
        Layout.fillWidth: true
        visible: App.settings.workHoursEnabled
        label: qsTr("To")
        unit: "time"
        from: 0
        to: 1439
        value: App.settings.workDayEnd
        onPicked: v => App.settings.workDayEnd = v
    }
    Hint {
        visible: App.settings.workHoursEnabled && text !== ""
        text: App.settings.workDays === 0 ? qsTr("No day is selected, so there will be no reminders.")
            : App.settings.workDayStart === App.settings.workDayEnd ? qsTr("Same start and end: the whole day counts.")
            : App.settings.workDayStart > App.settings.workDayEnd ? qsTr("Ends the next morning.") : ""
    }

    Divider {}

    SectionLabel { text: qsTr("CALLS") }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Wait while the microphone or camera is in use")
        checked: App.settings.meetingHold
        onToggled: App.settings.meetingHold = checked
    }
    Hint { text: qsTr("Only reads Windows' own list of apps using them. Nothing is recorded.") }

    Divider {}

    SectionLabel { text: qsTr("WHEN A FULLSCREEN APP IS ACTIVE") }
    FullscreenPicker { Layout.fillWidth: true }

    SectionLabel {
        Layout.topMargin: 4
        text: qsTr("PAUSE BREAKS FOR THESE APPS")
    }
    TextBox {
        Layout.fillWidth: true
        text: App.settings.excludedApps
        placeholderText: qsTr("e.g. zoom.exe, teams.exe, obs64.exe")
        onEditingFinished: App.settings.excludedApps = text
    }
}

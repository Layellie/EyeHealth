import QtQuick
import QtQuick.Layouts
import EyeHealth

SubPage {
    id: root
    title: qsTr("Appearance")

    readonly property bool automatic: App.settings.autoTheme !== 0
    property bool editingNight: false
    Component.onCompleted: editingNight = App.activeTheme !== App.settings.dayTheme

    SectionLabel { text: qsTr("THEME") }
    PillSelector {
        Layout.fillWidth: true
        model: [
            { text: qsTr("Always"), value: 0 },
            { text: qsTr("Windows"), value: 1 },
            { text: qsTr("Clock"), value: 2 }
        ]
        currentValue: App.settings.autoTheme
        onPicked: v => App.settings.autoTheme = v
    }
    Hint {
        visible: root.automatic
        text: App.settings.autoTheme === 1 ? qsTr("Follows the light or dark app mode of Windows.")
                                           : qsTr("Switches at the times you choose.")
    }
    StepperRow {
        Layout.fillWidth: true
        visible: App.settings.autoTheme === 2
        label: qsTr("Day starts")
        unit: "time"
        from: 0
        to: 1439
        value: App.settings.dayStart
        onPicked: v => App.settings.dayStart = v
    }
    StepperRow {
        Layout.fillWidth: true
        visible: App.settings.autoTheme === 2
        label: qsTr("Night starts")
        unit: "time"
        from: 0
        to: 1439
        value: App.settings.nightStart
        onPicked: v => App.settings.nightStart = v
    }
    PillSelector {
        Layout.fillWidth: true
        visible: root.automatic
        model: [{ text: qsTr("Day theme"), value: false }, { text: qsTr("Night theme"), value: true }]
        currentValue: root.editingNight
        onPicked: v => root.editingNight = v
    }
    ThemePicker {
        Layout.fillWidth: true
        selected: !root.automatic ? App.settings.theme
                : root.editingNight ? App.settings.nightTheme : App.settings.dayTheme
        onPicked: id => {
            if (!root.automatic) App.settings.theme = id
            else if (root.editingNight) App.settings.nightTheme = id
            else App.settings.dayTheme = id
        }
    }

    Divider {}

    SectionLabel { text: qsTr("ACCENT COLOR") }
    AccentPicker { Layout.fillWidth: true }

    Divider {}

    SectionLabel { text: qsTr("OLED") }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Burn-in protection")
        checked: App.settings.pixelShift
        onToggled: App.settings.pixelShift = checked
    }
    Hint { text: qsTr("The mini counter and the break screen shift slightly from time to time.") }
}

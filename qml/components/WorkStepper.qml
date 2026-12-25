import EyeHealth

StepperRow {
    label: qsTr("Work")
    unit: "min"
    to: 240
    steps: [5, 10, 15, 20, 25, 30, 45, 60, 90, 120, 180, 240]
    value: App.settings.workMinutes
    onPicked: v => App.settings.workMinutes = v
}

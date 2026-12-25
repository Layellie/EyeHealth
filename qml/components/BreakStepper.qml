import EyeHealth

StepperRow {
    label: qsTr("Break")
    unit: "sec"
    to: 1800
    steps: [10, 15, 20, 30, 45, 60, 120, 180, 300, 600, 900, 1200, 1800]
    value: App.settings.breakSeconds
    onPicked: v => App.settings.breakSeconds = v
}

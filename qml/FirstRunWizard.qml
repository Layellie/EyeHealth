import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

Item {
    id: root
    property var stackRef
    property var homeComponent
    property int step: 0

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.step

            // Step 0 — welcome + language
            ColumnLayout {
                spacing: 14
                Item { Layout.fillHeight: true }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("Welcome to EyeHealth")
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Regular short breaks may help reduce digital eye strain. Let's set things up in three quick steps.")
                    color: Theme.textDim
                    horizontalAlignment: Text.AlignHCenter
                    font.family: Theme.fontFamily
                    font.pixelSize: 13
                    wrapMode: Text.Wrap
                }
                PillSelector {
                    Layout.alignment: Qt.AlignHCenter
                    model: [{ text: "English", value: "en" }, { text: "Türkçe", value: "tr" }]
                    currentValue: App.settings.language === ""
                                  ? (Qt.locale().name.startsWith("tr") ? "tr" : "en")
                                  : App.settings.language
                    onPicked: v => App.setLanguage(v)
                }
                Item { Layout.fillHeight: true }
            }

            // Step 1 — durations
            ColumnLayout {
                spacing: 18
                Text {
                    text: qsTr("How often do you want breaks?")
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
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
            }

            // Step 2 — fullscreen behavior
            ColumnLayout {
                spacing: 12
                Text {
                    Layout.fillWidth: true
                    text: qsTr("What should happen when you're in fullscreen — a game, movie or presentation?")
                    color: Theme.text
                    wrapMode: Text.Wrap
                    font.family: Theme.fontFamily
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                }
                AppRadio {
                    Layout.fillWidth: true
                    text: qsTr("Postpone the break silently")
                    description: qsTr("The break waits until you leave fullscreen. No interruption at all.")
                    checked: App.settings.fullscreenBehavior === 0
                    onClicked: App.settings.fullscreenBehavior = 0
                }
                AppRadio {
                    Layout.fillWidth: true
                    text: qsTr("Play a soft chime only")
                    description: qsTr("You hear a short sound when it's time, the break itself waits.")
                    checked: App.settings.fullscreenBehavior === 1
                    onClicked: App.settings.fullscreenBehavior = 1
                }
                AppRadio {
                    Layout.fillWidth: true
                    text: qsTr("Show the break anyway")
                    description: qsTr("The break overlay appears even over games and videos.")
                    checked: App.settings.fullscreenBehavior === 2
                    onClicked: App.settings.fullscreenBehavior = 2
                }
                Item { Layout.fillHeight: true }
            }
        }

        // dots
        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: 6
            Repeater {
                model: 3
                Rectangle {
                    required property int index
                    width: 8; height: 8; radius: 4
                    color: index === root.step ? Theme.accent : Theme.surface
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            GhostButton {
                text: qsTr("Back")
                visible: root.step > 0
                onClicked: root.step--
            }
            Item { Layout.fillWidth: true }
            AccentButton {
                text: root.step < 2 ? qsTr("Next") : qsTr("Start taking breaks")
                onClicked: {
                    if (root.step < 2) {
                        root.step++
                        return
                    }
                    App.settings.firstRunDone = true
                    root.stackRef.replace(root.homeComponent)
                }
            }
        }
    }
}

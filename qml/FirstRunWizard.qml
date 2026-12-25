pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import EyeHealth

Item {
    id: root
    property var stackRef
    property var homeComponent
    property int step: 0

    component Heading: Text {
        Layout.fillWidth: true
        color: Theme.text
        font.family: Theme.fontFamily
        font.pixelSize: 15
        font.weight: Font.DemiBold
        wrapMode: Text.Wrap
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.step

            // Step 0: welcome + language
            ColumnLayout {
                spacing: 12
                Item { Layout.fillHeight: true }
                Heading {
                    text: qsTr("Welcome to EyeHealth")
                    font.pixelSize: 18
                    horizontalAlignment: Text.AlignHCenter
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Regular short breaks may help reduce digital eye strain. Let's set things up in three quick steps.")
                    color: Theme.textDim
                    horizontalAlignment: Text.AlignHCenter
                    font.family: Theme.fontFamily
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                }
                PillSelector {
                    Layout.fillWidth: true
                    model: [{ text: "English", value: "en" }, { text: "Türkçe", value: "tr" }]
                    currentValue: App.currentLanguage
                    onPicked: v => App.setLanguage(v)
                }
                Item { Layout.fillHeight: true }
            }

            // Step 1: durations
            ColumnLayout {
                spacing: 12
                Heading { text: qsTr("How often do you want breaks?") }
                WorkStepper { Layout.fillWidth: true }
                BreakStepper { Layout.fillWidth: true }
                Item { Layout.fillHeight: true }
            }

            // Step 2: fullscreen behavior
            ColumnLayout {
                spacing: 12
                Heading { text: qsTr("What should happen when you're in fullscreen — a game, movie or presentation?") }
                FullscreenPicker { Layout.fillWidth: true }
                Item { Layout.fillHeight: true }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: 3
                Rectangle {
                    required property int index
                    Layout.preferredWidth: 7
                    Layout.preferredHeight: 7
                    radius: 4
                    color: index === root.step ? Theme.accent : Theme.border
                }
            }
            Item { Layout.fillWidth: true }
            GhostButton {
                text: qsTr("Back")
                visible: root.step > 0
                onClicked: root.step--
            }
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

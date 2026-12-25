pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

// The theme's own accent, a few ready colors, or any hex value.
ColumnLayout {
    id: root
    spacing: 8
    readonly property var presets: [
        { color: "",        name: qsTr("Theme color") },
        { color: "#4c8dff", name: qsTr("Blue") },
        { color: "#26a69a", name: qsTr("Teal") },
        { color: "#4caf6d", name: qsTr("Green") },
        { color: "#e0a526", name: qsTr("Yellow") },
        { color: "#ef7d3b", name: qsTr("Orange") },
        { color: "#e5575f", name: qsTr("Red") },
        { color: "#a779e9", name: qsTr("Purple") }
    ]

    RowLayout {
        Layout.fillWidth: true
        spacing: 0
        Repeater {
            model: root.presets
            AbstractButton {
                id: dot
                required property var modelData
                readonly property bool active: App.settings.accentColor.toLowerCase() === modelData.color
                Layout.fillWidth: true
                Layout.preferredHeight: 28
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.name
                Accessible.checked: active
                ToolTip.text: modelData.name
                ToolTip.visible: hovered
                ToolTip.delay: 600
                onClicked: App.settings.accentColor = modelData.color
                contentItem: Item {
                    Rectangle {
                        anchors.centerIn: parent
                        width: 26; height: 26; radius: 13
                        color: "transparent"
                        border.width: dot.active || dot.visualFocus ? 2 : dot.hovered ? 1 : 0
                        border.color: dot.active ? Theme.text : Theme.textDim
                    }
                    Rectangle {
                        anchors.centerIn: parent
                        width: 18; height: 18; radius: 9
                        color: dot.modelData.color === "" ? Theme.current.accent : dot.modelData.color
                        Text {
                            anchors.centerIn: parent
                            visible: dot.modelData.color === ""
                            text: "A"
                            color: Theme.current.accentText
                            font.family: Theme.fontFamily
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                        }
                    }
                }
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        Text {
            Layout.fillWidth: true
            text: qsTr("Your own color")
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 12
        }
        TextBox {
            id: hexField
            Layout.preferredWidth: 90
            text: App.settings.accentColor
            placeholderText: "#4c8dff"
            maximumLength: 7
            validator: RegularExpressionValidator { regularExpression: /#?[0-9a-fA-F]{6}/ }
            Accessible.name: qsTr("Your own color")
            function commit() {
                App.settings.accentColor = text === "" || text.startsWith("#") ? text : "#" + text
                text = Qt.binding(() => App.settings.accentColor)
            }
            onAccepted: commit()
            // An unfinished value is not accepted; show the color in use again.
            onActiveFocusChanged: if (!activeFocus) text = Qt.binding(() => App.settings.accentColor)
            onTextEdited: if (text === "" || acceptableInput) commit()
        }
    }
}

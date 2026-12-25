pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Grid {
    id: root
    property string selected: ""
    signal picked(string id)
    columns: 3
    spacing: 8

    Repeater {
        model: Theme.list
        AbstractButton {
            id: swatch
            required property var modelData
            readonly property var colors: Theme.palettes[modelData.id]
            readonly property bool active: modelData.id === root.selected
            width: (root.width - root.spacing * (root.columns - 1)) / root.columns
            height: 52
            text: modelData.name
            Accessible.role: Accessible.RadioButton
            Accessible.checked: active
            onClicked: root.picked(modelData.id)

            // Miniature of the theme: ring, text line, dim line.
            contentItem: Item {
                Rectangle {
                    id: preview
                    width: parent.width
                    height: 34
                    radius: Theme.radius
                    color: swatch.colors.bg
                    border.width: swatch.active || swatch.visualFocus ? 2 : 1
                    border.color: swatch.active ? Theme.accent
                                : swatch.hovered || swatch.visualFocus ? Theme.textDim : Theme.border
                    Rectangle {
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        width: 14; height: 14; radius: 7
                        color: "transparent"
                        border.width: 3
                        border.color: swatch.colors.accent
                    }
                    Column {
                        x: 32
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 4
                        Rectangle { width: 32; height: 4; radius: 2; color: swatch.colors.text }
                        Rectangle { width: 20; height: 4; radius: 2; color: swatch.colors.textDim }
                    }
                }
                Text {
                    anchors.top: preview.bottom
                    anchors.topMargin: 2
                    width: parent.width
                    text: swatch.text
                    color: swatch.active ? Theme.text : Theme.textDim
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                }
            }
        }
    }
}

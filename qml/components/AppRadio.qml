import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

RadioButton {
    id: root
    property string description: ""
    font.family: Theme.fontFamily
    font.pixelSize: 13
    indicator: Rectangle {
        implicitWidth: 18
        implicitHeight: 18
        radius: 9
        y: 2
        color: "transparent"
        border.color: root.checked ? Theme.accent : Theme.border
        border.width: 2
        Rectangle {
            anchors.centerIn: parent
            width: 8; height: 8; radius: 4
            color: Theme.accent
            visible: root.checked
        }
    }
    contentItem: Column {
        leftPadding: root.indicator.width + 10
        spacing: 2
        Text {
            text: root.text
            color: Theme.text
            font: root.font
            wrapMode: Text.Wrap
            width: parent.width - parent.leftPadding
        }
        Text {
            text: root.description
            visible: root.description !== ""
            color: Theme.textDim
            font.family: Theme.fontFamily
            font.pixelSize: 11
            wrapMode: Text.Wrap
            width: parent.width - parent.leftPadding
        }
    }
}

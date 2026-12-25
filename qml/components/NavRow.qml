import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

// Row that opens another page: icon, title, a line about what is inside, chevron.
AbstractButton {
    id: root
    property string glyph: ""
    property string detail: ""

    implicitHeight: 41
    Accessible.name: text
    Accessible.description: detail

    contentItem: Item {
        Text {
            x: 12
            anchors.verticalCenter: parent.verticalCenter
            text: root.glyph
            color: Theme.accent
            font.family: Theme.iconFont
            font.pixelSize: 16
        }
        Column {
            x: 40
            width: parent.width - 66
            anchors.verticalCenter: parent.verticalCenter
            Text {
                width: parent.width
                text: root.text
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 12
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: root.detail
                color: Theme.textDim
                font.family: Theme.fontFamily
                font.pixelSize: 10
                elide: Text.ElideRight
            }
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: "\uE76C"
            color: Theme.textDim
            font.family: Theme.iconFont
            font.pixelSize: 10
        }
    }
    background: Rectangle {
        radius: Theme.radius
        color: root.down || root.hovered ? Theme.surfaceHover : Theme.surface
        border.color: root.visualFocus ? Theme.accent : Theme.border
        border.width: root.visualFocus ? 2 : 1
    }
}

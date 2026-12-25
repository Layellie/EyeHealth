import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Button {
    id: root
    font.family: Theme.fontFamily
    font.pixelSize: 12
    padding: 8
    leftPadding: 12
    rightPadding: 12
    opacity: enabled ? 1.0 : 0.4
    contentItem: Text {
        text: root.text
        color: Theme.text
        font: root.font
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Theme.radius
        color: root.down || root.hovered ? Theme.surfaceHover : Theme.surface
        border.color: root.visualFocus ? Theme.accent : Theme.border
        border.width: root.visualFocus ? 2 : 1
    }
}

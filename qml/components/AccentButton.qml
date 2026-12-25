import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Button {
    id: root
    font.family: Theme.fontFamily
    font.pixelSize: 12
    font.weight: Font.DemiBold
    padding: 8
    leftPadding: 12
    rightPadding: 12
    contentItem: Text {
        text: root.text
        color: Theme.outlined ? Theme.accent : Theme.accentText
        font: root.font
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Theme.radius
        color: Theme.outlined ? (root.hovered ? Theme.surfaceHover : Theme.bg)
             : root.down ? Qt.darker(Theme.accent, 1.15)
             : root.hovered ? Theme.accentHover : Theme.accent
        border.width: root.visualFocus ? 2 : Theme.outlined ? 1 : 0
        border.color: root.visualFocus && !Theme.outlined ? Theme.text : Theme.accent
    }
}

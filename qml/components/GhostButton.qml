import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Button {
    id: root
    font.family: Theme.fontFamily
    font.pixelSize: 13
    padding: 9
    leftPadding: 16
    rightPadding: 16
    contentItem: Text {
        text: root.text
        color: root.hovered ? Theme.text : Theme.textDim
        font: root.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        Behavior on color { ColorAnimation { duration: 100 } }
    }
    background: Rectangle {
        radius: Theme.radius
        color: root.down ? Theme.surfaceHover : root.hovered ? Theme.surface : "transparent"
        border.color: Theme.border
        border.width: 1
        Behavior on color { ColorAnimation { duration: 100 } }
    }
}

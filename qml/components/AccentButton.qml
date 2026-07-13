import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Button {
    id: root
    font.family: Theme.fontFamily
    font.pixelSize: 13
    font.weight: Font.Medium
    padding: 9
    leftPadding: 18
    rightPadding: 18
    contentItem: Text {
        text: root.text
        color: "white"
        font: root.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Theme.radius
        color: root.down ? Qt.darker(Theme.accent, 1.15)
             : root.hovered ? Theme.accentHover : Theme.accent
        Behavior on color { ColorAnimation { duration: 100 } }
    }
}

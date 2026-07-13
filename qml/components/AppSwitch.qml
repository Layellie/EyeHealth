import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Switch {
    id: root
    font.family: Theme.fontFamily
    font.pixelSize: 13
    indicator: Rectangle {
        implicitWidth: 40
        implicitHeight: 22
        x: root.width - width
        y: (root.height - height) / 2
        radius: height / 2
        color: root.checked ? Theme.accent : Theme.surface
        border.color: root.checked ? Theme.accent : Theme.border
        Behavior on color { ColorAnimation { duration: 120 } }
        Rectangle {
            width: 16; height: 16; radius: 8
            y: 3
            x: root.checked ? parent.width - width - 3 : 3
            color: "white"
            Behavior on x { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
        }
    }
    contentItem: Text {
        text: root.text
        color: Theme.text
        font: root.font
        verticalAlignment: Text.AlignVCenter
        rightPadding: root.indicator.width + 12
    }
}

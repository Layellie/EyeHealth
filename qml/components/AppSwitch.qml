import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Switch {
    id: root
    font.family: Theme.fontFamily
    font.pixelSize: 12
    padding: 5
    leftPadding: 0
    rightPadding: 0
    opacity: enabled ? 1.0 : 0.45
    indicator: Rectangle {
        implicitWidth: 34
        implicitHeight: 18
        x: root.width - width
        y: (root.height - height) / 2
        radius: height / 2
        color: root.checked && !Theme.outlined ? Theme.accent : Theme.surface
        border.color: root.checked || root.visualFocus ? Theme.accent : Theme.border
        border.width: root.visualFocus ? 2 : 1
        Behavior on color { ColorAnimation { duration: 120 } }
        Rectangle {
            width: 12; height: 12; radius: 6
            y: 3
            x: root.checked ? parent.width - width - 3 : 3
            color: !root.checked ? Theme.textDim : Theme.outlined ? Theme.accent : Theme.accentText
            Behavior on x { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
        }
    }
    contentItem: Text {
        text: root.text
        color: Theme.text
        font: root.font
        wrapMode: Text.Wrap
        verticalAlignment: Text.AlignVCenter
        rightPadding: root.indicator.width + 10
    }
}

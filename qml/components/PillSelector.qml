pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Row {
    id: root
    property var model: []          // [{text, value}]
    property var currentValue
    signal picked(var value)
    spacing: 6

    Repeater {
        model: root.model
        AbstractButton {
            id: pill
            required property var modelData
            readonly property bool active: modelData.value === root.currentValue
            text: modelData.text
            // Share the row equally when the selector was given a width.
            width: root.width > 0 ? (root.width - root.spacing * (root.model.length - 1)) / root.model.length
                                  : implicitWidth
            padding: 6
            leftPadding: 8
            rightPadding: 8
            Accessible.role: Accessible.RadioButton
            Accessible.checked: active
            onClicked: root.picked(modelData.value)
            contentItem: Text {
                text: pill.text
                color: !pill.active ? Theme.text : Theme.outlined ? Theme.accent : Theme.accentText
                font.family: Theme.fontFamily
                font.pixelSize: 12
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
            }
            background: Rectangle {
                radius: Theme.radius
                color: pill.active && !Theme.outlined ? Theme.accent
                     : pill.hovered ? Theme.surfaceHover : Theme.surface
                border.color: pill.visualFocus ? Theme.text : pill.active ? Theme.accent : Theme.border
                border.width: pill.visualFocus ? 2 : 1
            }
        }
    }
}

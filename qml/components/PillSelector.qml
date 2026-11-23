pragma ComponentBehavior: Bound
import QtQuick
import EyeHealth

Flow {
    id: root
    property var model: []          // [{text, value}]
    property var currentValue
    signal picked(var value)
    spacing: 6

    Repeater {
        model: root.model
        Rectangle {
            id: pill
            required property var modelData
            readonly property bool active: modelData.value === root.currentValue
            width: label.implicitWidth + 24
            height: 30
            radius: 15
            color: active ? Theme.accent : hover.hovered ? Theme.surfaceHover : Theme.surface
            border.color: active ? Theme.accent : Theme.border
            Behavior on color { ColorAnimation { duration: 100 } }
            Text {
                id: label
                anchors.centerIn: parent
                text: pill.modelData.text
                color: pill.active ? "white" : Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 12
            }
            HoverHandler { id: hover }
            TapHandler { onTapped: root.picked(pill.modelData.value) }
        }
    }
}

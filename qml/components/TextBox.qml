import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

TextField {
    id: root
    placeholderTextColor: Theme.textDim
    color: Theme.text
    selectionColor: Theme.accent
    selectedTextColor: Theme.accentText
    font.family: Theme.fontFamily
    font.pixelSize: 12
    padding: 7
    background: Rectangle {
        radius: Theme.radius
        color: Theme.surface
        border.color: root.activeFocus ? Theme.accent : Theme.border
    }
}

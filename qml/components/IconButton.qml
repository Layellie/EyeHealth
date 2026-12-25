import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

// Square button with a single glyph. `label` is what screen readers and the tooltip say.
AbstractButton {
    id: root
    property string glyph: ""
    property string label: ""
    property int glyphSize: 12
    property bool bordered: false

    implicitWidth: 28
    implicitHeight: 28
    opacity: enabled ? 1.0 : 0.35
    Accessible.name: label
    ToolTip.text: label
    ToolTip.visible: hovered && label !== ""
    ToolTip.delay: 600

    contentItem: Text {
        text: root.glyph
        color: root.hovered || root.visualFocus ? Theme.text : Theme.textDim
        font.family: Theme.iconFont
        font.pixelSize: root.glyphSize
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Theme.radius - 2
        color: root.down || root.hovered ? Theme.surfaceHover : root.bordered ? Theme.surface : "transparent"
        border.width: root.visualFocus ? 2 : root.bordered ? 1 : 0
        border.color: root.visualFocus ? Theme.accent : Theme.border
    }
}

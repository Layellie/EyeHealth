pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

// Seven toggles, Monday first. `days` has one bit per weekday, Monday = bit 0.
Row {
    id: root
    property int days: 0
    signal picked(int days)
    spacing: 4

    Repeater {
        model: 7
        AbstractButton {
            id: day
            required property int index
            readonly property bool active: (root.days & (1 << index)) !== 0
            readonly property int weekday: (index + 1) % 7      // Locale counts from Sunday = 0
            width: (root.width - root.spacing * 6) / 7
            height: 28
            text: Qt.locale(App.currentLanguage).standaloneDayName(weekday, Locale.ShortFormat)
            Accessible.role: Accessible.CheckBox
            Accessible.name: Qt.locale(App.currentLanguage).standaloneDayName(weekday, Locale.LongFormat)
            Accessible.checked: active
            onClicked: root.picked(root.days ^ (1 << index))
            contentItem: Text {
                text: day.text
                color: !day.active ? Theme.textDim : Theme.outlined ? Theme.accent : Theme.accentText
                font.family: Theme.fontFamily
                font.pixelSize: 11
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                radius: Theme.radius - 2
                color: day.active && !Theme.outlined ? Theme.accent
                     : day.hovered ? Theme.surfaceHover : Theme.surface
                border.color: day.visualFocus ? Theme.text : day.active ? Theme.accent : Theme.border
                border.width: day.visualFocus ? 2 : 1
            }
        }
    }
}

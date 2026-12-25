pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

// Completed breaks of the last seven days, today on the right.
Row {
    id: root
    readonly property var counts: App.settings.lastSevenDays
    readonly property int peak: Math.max(1, ...counts)
    spacing: 4

    Repeater {
        model: root.counts
        Item {
            id: day
            required property int index
            required property int modelData
            width: 8
            height: root.height
            readonly property string tip: {
                const date = new Date()
                date.setDate(date.getDate() - (6 - index))
                const name = Qt.locale(App.currentLanguage).dayName(date.getDay(), Locale.LongFormat)
                return qsTr("%1: %2 breaks").arg(name).arg(modelData)
            }
            Accessible.role: Accessible.StaticText
            Accessible.name: tip
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: Math.max(3, parent.height * day.modelData / root.peak)
                radius: 2
                color: day.index === 6 ? Theme.accent : Theme.textDim
                opacity: day.modelData === 0 ? 0.35 : day.index === 6 ? 1.0 : 0.6
            }
            HoverHandler { id: hover }
            ToolTip.visible: hover.hovered
            ToolTip.text: tip
        }
    }
}

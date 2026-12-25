import QtQuick
import EyeHealth

// Moves static content by a pixel or two now and then, so an OLED panel does not wear in one place.
// Add dx/dy (0..2 * reach) to the position of the content.
Item {
    id: root
    property int reach: 2
    property int interval: 180000
    readonly property bool active: App.settings.pixelShift
    readonly property int dx: active ? Math.round(reach * (1 + Math.cos(step * Math.PI / 4))) : reach
    readonly property int dy: active ? Math.round(reach * (1 + Math.sin(step * Math.PI / 4))) : reach
    property int step: Math.floor(Math.random() * 8)

    visible: false
    Timer {
        interval: root.interval
        repeat: true
        running: root.active
        onTriggered: root.step = (root.step + 1) % 8
    }
}

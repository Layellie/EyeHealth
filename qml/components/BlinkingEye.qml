import QtQuick
import QtQuick.Shapes
import EyeHealth

// Line drawing of an eye that blinks slowly and completely.
Item {
    id: root
    property bool running: true
    property real open          // 0 = closed, 1 = wide open
    implicitWidth: 160
    implicitHeight: width * 0.55

    SequentialAnimation on open {
        running: root.running
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 340; easing.type: Easing.InOutQuad }
        PauseAnimation { duration: 1400 }
        NumberAnimation { to: 0; duration: 280; easing.type: Easing.InOutQuad }
        PauseAnimation { duration: 450 }
    }

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.accent
            strokeWidth: Math.max(2, root.width / 32)
            fillColor: "transparent"
            joinStyle: ShapePath.RoundJoin
            startX: root.width * 0.04
            startY: root.height / 2
            PathQuad {
                x: root.width * 0.96; y: root.height / 2
                controlX: root.width / 2; controlY: root.height / 2 - root.height * 0.92 * root.open
            }
            PathQuad {
                x: root.width * 0.04; y: root.height / 2
                controlX: root.width / 2; controlY: root.height / 2 + root.height * 0.92 * root.open
            }
        }
    }
    Rectangle {
        anchors.centerIn: parent
        width: root.width * 0.24
        height: Math.min(width, root.height * 0.8 * root.open)
        radius: height / 2
        color: Theme.accent
    }
}

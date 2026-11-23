import QtQuick
import QtQuick.Shapes
import EyeHealth

Item {
    id: root
    property real progress: 0
    property string timeText: "00:00"
    property string captionText: ""
    property int size: 220
    readonly property bool animating: root.visible
                                      && root.Window.window !== null
                                      && root.Window.window.visible
                                      && root.Window.window.visibility !== Window.Minimized
    width: size
    height: size

    Shape {
        anchors.fill: parent
        antialiasing: true
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.surface
            strokeWidth: 10
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: root.width / 2; centerY: root.height / 2
                radiusX: root.width / 2 - 8; radiusY: root.height / 2 - 8
                startAngle: -90
                sweepAngle: 360
            }
        }
        ShapePath {
            strokeColor: Theme.accent
            strokeWidth: 10
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: root.width / 2; centerY: root.height / 2
                radiusX: root.width / 2 - 8; radiusY: root.height / 2 - 8
                startAngle: -90
                sweepAngle: 360 * root.progress
                Behavior on sweepAngle {
                    enabled: root.animating
                    NumberAnimation { duration: 400; easing.type: Easing.OutCubic }
                }
            }
        }
    }
    Column {
        anchors.centerIn: parent
        spacing: 4
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.timeText
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 44
            font.weight: Font.Light
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.captionText
            color: Theme.textDim
            font.family: Theme.fontFamily
            font.pixelSize: 12
        }
    }
}

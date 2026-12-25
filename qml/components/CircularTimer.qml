import QtQuick
import QtQuick.Shapes
import EyeHealth

Item {
    id: root
    property real progress: 0
    property string timeText: ""
    property string captionText: ""
    property int size: 150
    property int thickness: 7
    property int timeSize: 34
    property real shownProgress: 0
    readonly property real arcRadius: (size - thickness) / 2

    implicitWidth: size
    implicitHeight: size

    // The per-second step is far too small to see, so animating it would only burn GPU time.
    // Jumps (skip, reset, new phase) are still animated.
    onProgressChanged: {
        sweep.stop()
        if (visible && Math.abs(progress - shownProgress) > 0.02) {
            sweep.to = progress
            sweep.start()
        } else {
            shownProgress = progress
        }
    }
    NumberAnimation {
        id: sweep
        target: root
        property: "shownProgress"
        duration: 350
        easing.type: Easing.OutCubic
    }

    Shape {
        anchors.fill: parent
        antialiasing: true
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.outlined ? Theme.surfaceHover : Theme.surface
            strokeWidth: root.thickness
            fillColor: "transparent"
            PathAngleArc {
                centerX: root.size / 2; centerY: root.size / 2
                radiusX: root.arcRadius; radiusY: root.arcRadius
                startAngle: -90
                sweepAngle: 360
            }
        }
        ShapePath {
            strokeColor: Theme.accent
            strokeWidth: root.thickness
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: root.size / 2; centerY: root.size / 2
                radiusX: root.arcRadius; radiusY: root.arcRadius
                startAngle: -90
                sweepAngle: 360 * root.shownProgress
            }
        }
    }
    Column {
        anchors.centerIn: parent
        visible: root.timeText !== ""
        width: root.size - 2 * root.thickness - 20
        Text {
            width: parent.width
            text: root.timeText
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: root.timeSize
            font.weight: Font.Light
            horizontalAlignment: Text.AlignHCenter
        }
        Text {
            width: parent.width
            visible: text !== ""
            text: root.captionText
            color: Theme.textDim
            font.family: Theme.fontFamily
            font.pixelSize: 11
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
        }
    }
}

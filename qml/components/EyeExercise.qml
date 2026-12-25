pragma ComponentBehavior: Bound
import QtQuick
import EyeHealth

// One animated exercise. `instruction` is the text to show under it.
Item {
    id: root
    readonly property var kinds: ["follow", "focus", "blink"]
    property string kind: "follow"
    readonly property string instruction:
        kind === "follow" ? qsTr("Follow the dot with your eyes, keep your head still.")
      : kind === "blink" ? qsTr("Blink together with the eye: slowly and completely.")
      : lookNear ? qsTr("Hold up a finger and look at its tip.")
                 : qsTr("Now look at the farthest point you can see.")
    property bool lookNear: true

    Loader {
        anchors.fill: parent
        sourceComponent: root.kind === "follow" ? followComp : root.kind === "blink" ? blinkComp
                       : root.kind === "focus" ? focusComp : null
    }

    // A lying figure eight, eight seconds a round.
    Component {
        id: followComp
        Item {
            id: field
            property real angle
            NumberAnimation on angle { from: 0; to: 2 * Math.PI; duration: 8000; loops: Animation.Infinite }
            Rectangle {
                width: 30; height: 30; radius: 15
                color: Theme.accent
                x: (field.width - width) / 2 * (1 + Math.sin(field.angle))
                y: (field.height - height) / 2 * (1 + Math.sin(2 * field.angle))
            }
        }
    }
    Component {
        id: blinkComp
        Item { BlinkingEye { anchors.centerIn: parent; width: 260 } }
    }
    // A big ring for near, a small one for far. Four seconds each.
    Component {
        id: focusComp
        Item {
            Component.onCompleted: root.lookNear = true
            Timer {
                interval: 4000
                repeat: true
                running: true
                onTriggered: root.lookNear = !root.lookNear
            }
            Rectangle {
                anchors.centerIn: parent
                width: root.lookNear ? 210 : 44
                height: width
                radius: width / 2
                color: "transparent"
                border.color: Theme.accent
                border.width: 5
                Behavior on width { NumberAnimation { duration: 900; easing.type: Easing.InOutCubic } }
            }
        }
    }
}

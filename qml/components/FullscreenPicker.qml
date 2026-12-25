import QtQuick
import EyeHealth

Column {
    id: root
    spacing: 6
    readonly property var descriptions: [
        qsTr("The break waits until you leave fullscreen. No interruption at all."),
        qsTr("You hear a short sound when it's time, the break itself waits."),
        qsTr("The break overlay appears even over games and videos.")
    ]
    PillSelector {
        width: root.width
        model: [
            { text: qsTr("Wait"), value: 0 },
            { text: qsTr("Chime"), value: 1 },
            { text: qsTr("Show"), value: 2 }
        ]
        currentValue: App.settings.fullscreenBehavior
        onPicked: v => App.settings.fullscreenBehavior = v
    }
    Text {
        width: root.width
        text: root.descriptions[App.settings.fullscreenBehavior]
        color: Theme.textDim
        font.family: Theme.fontFamily
        font.pixelSize: 11
        wrapMode: Text.Wrap
    }
}

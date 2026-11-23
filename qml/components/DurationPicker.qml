import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Column {
    id: root
    property string label: ""
    property var presets: []            // [{text, value}]
    property int currentValue: 0
    property string customUnitSuffix: ""
    property int customMax: 180
    property bool customOpen: false
    signal picked(int value)

    readonly property bool isCustom: !presets.some(p => p.value === currentValue)
    spacing: 8

    Text {
        text: root.label
        color: Theme.textDim
        font.family: Theme.fontFamily
        font.pixelSize: 12
        font.letterSpacing: 0.5
    }
    PillSelector {
        width: parent.width
        model: root.presets.concat([{ text: qsTr("Custom"), value: -1 }])
        currentValue: (root.isCustom || root.customOpen) ? -1 : root.currentValue
        onPicked: v => {
            if (v !== -1) {
                root.customOpen = false
                root.picked(v)
            } else {
                root.customOpen = true
            }
        }
    }
    Row {
        visible: root.isCustom || root.customOpen
        spacing: 8
        SpinBox {
            id: spin
            from: 1
            to: root.customMax
            editable: true
            Component.onCompleted: spin.value = root.currentValue > 0 ? root.currentValue : 1
            Connections {
                target: root
                function onCurrentValueChanged() {
                    const v = root.currentValue > 0 ? root.currentValue : 1
                    if (spin.value !== v) spin.value = v
                }
            }
            font.family: Theme.fontFamily
            font.pixelSize: 13
            contentItem: TextInput {
                text: spin.textFromValue(spin.value, spin.locale)
                color: Theme.text
                font: spin.font
                horizontalAlignment: Qt.AlignHCenter
                verticalAlignment: Qt.AlignVCenter
                readOnly: !spin.editable
                validator: spin.validator
            }
            background: Rectangle {
                radius: Theme.radius
                color: Theme.surface
                border.color: Theme.border
                implicitWidth: 120
                implicitHeight: 32
            }
            up.indicator: Rectangle {
                x: spin.width - width
                height: spin.height
                width: 28
                color: spin.up.hovered ? Theme.surfaceHover : "transparent"
                radius: Theme.radius
                Text { anchors.centerIn: parent; text: "+"; color: Theme.text; font.pixelSize: 15 }
            }
            down.indicator: Rectangle {
                height: spin.height
                width: 28
                color: spin.down.hovered ? Theme.surfaceHover : "transparent"
                radius: Theme.radius
                Text { anchors.centerIn: parent; text: "−"; color: Theme.text; font.pixelSize: 15 }
            }
            onValueModified: root.picked(value)
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.customUnitSuffix
            color: Theme.textDim
            font.family: Theme.fontFamily
            font.pixelSize: 12
        }
    }
}

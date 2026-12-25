import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import EyeHealth

// "Label   − 20 min +". The buttons walk through `steps`; clicking the value lets you type any number.
RowLayout {
    id: root
    property string label: ""
    property int value: 0
    property int from: 1
    property int to: 240
    property var steps: []          // ascending
    property string unit: "min"     // "min", "sec", "count" or "time" (minutes after midnight)
    signal picked(int value)

    spacing: 2

    function format(v: int): string {
        if (unit === "count") return v.toString()
        if (unit === "time")
            return Math.floor(v / 60).toString().padStart(2, "0") + ":" + (v % 60).toString().padStart(2, "0")
        if (unit === "min") return qsTr("%1 min").arg(v)
        if (v < 60) return qsTr("%1 sec").arg(v)
        if (v % 60 === 0) return qsTr("%1 min").arg(v / 60)
        return qsTr("%1 min %2 sec").arg(Math.floor(v / 60)).arg(v % 60)
    }
    // "9", "930", "9:30" and "09:30" are all fine as a time of day.
    function parse(typed: string): real {
        if (unit !== "time") return parseInt(typed)
        const parts = typed.includes(":") ? typed.split(":")
                    : typed.length > 2 ? [typed.slice(0, -2), typed.slice(-2)] : [typed, "0"]
        const hours = parseInt(parts[0])
        const minutes = parseInt(parts[1] || "0")
        return hours < 24 && minutes < 60 ? hours * 60 + minutes : NaN
    }
    // Times go around the clock in half hours.
    function stepUp() {
        if (unit === "time") root.picked((Math.floor(root.value / 30) * 30 + 30) % 1440)
        else root.picked(steps.find(s => s > root.value) ?? to)
    }
    function stepDown() {
        if (unit === "time") root.picked((Math.ceil(root.value / 30) * 30 + 1410) % 1440)
        else root.picked(steps.filter(s => s < root.value).pop() ?? from)
    }

    Text {
        Layout.fillWidth: true
        text: root.label
        color: Theme.text
        font.family: Theme.fontFamily
        font.pixelSize: 12
        elide: Text.ElideRight
    }
    IconButton {
        glyph: "\uE738"
        glyphSize: 10
        label: qsTr("Decrease")
        enabled: root.unit === "time" || root.value > root.from
        autoRepeat: true
        onClicked: root.stepDown()
    }
    AbstractButton {
        id: valueButton
        Layout.preferredWidth: 78
        Layout.preferredHeight: 28
        Accessible.name: root.label + " " + root.format(root.value)
        onClicked: {
            editor.text = root.unit === "time" ? root.format(root.value) : root.value
            editor.visible = true
            editor.forceActiveFocus()
            editor.selectAll()
        }
        contentItem: Text {
            visible: !editor.visible
            text: root.format(root.value)
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 12
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: Theme.radius - 2
            color: valueButton.hovered ? Theme.surfaceHover : Theme.surface
            border.color: editor.visible || valueButton.visualFocus ? Theme.accent : Theme.border
        }
        TextInput {
            id: editor
            anchors.fill: parent
            visible: false
            color: Theme.text
            selectionColor: Theme.accent
            selectedTextColor: Theme.accentText
            font.family: Theme.fontFamily
            font.pixelSize: 12
            inputMethodHints: root.unit === "time" ? Qt.ImhTime : Qt.ImhDigitsOnly
            validator: RegularExpressionValidator { regularExpression: root.unit === "time" ? /\d{0,2}:?\d{0,2}/ : /\d{0,4}/ }
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            function commit() {
                if (!visible) return
                visible = false
                const typed = root.parse(text)
                if (!isNaN(typed))
                    root.picked(Math.min(root.to, Math.max(root.from, typed)))
            }
            onAccepted: commit()
            onActiveFocusChanged: if (!activeFocus) commit()
            Keys.onEscapePressed: visible = false
        }
    }
    IconButton {
        glyph: "\uE710"
        glyphSize: 10
        label: qsTr("Increase")
        enabled: root.unit === "time" || root.value < root.to
        autoRepeat: true
        onClicked: root.stepUp()
    }
}

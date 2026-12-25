import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

// Page with a fixed header and scrolling content, pushed onto the main StackView.
Item {
    id: root
    property string title: ""
    default property alias content: col.data
    function back() { root.StackView.view.pop() }

    Shortcut {
        sequences: [StandardKey.Back, "Escape"]
        enabled: root.StackView.status === StackView.Active
        onActivated: root.back()
    }

    RowLayout {
        id: header
        width: parent.width
        spacing: 6
        IconButton {
            glyph: "\uE72B"
            label: qsTr("Back")
            onClicked: root.back()
        }
        Text {
            Layout.fillWidth: true
            text: root.title
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
    }
    Flickable {
        id: flick
        anchors.top: header.bottom
        anchors.topMargin: 8
        anchors.bottom: parent.bottom
        width: parent.width + 10        // the scroll bar sits in the window margin
        contentHeight: col.implicitHeight + 8
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: ScrollBar {
            id: bar
            width: 6
            padding: 1
            visible: size < 1
            contentItem: Rectangle {
                radius: 2
                color: Theme.textDim
                opacity: bar.pressed ? 0.9 : 0.45
            }
        }
        ColumnLayout {
            id: col
            width: root.width
            spacing: 8
        }
    }
}

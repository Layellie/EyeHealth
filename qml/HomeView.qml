import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

Item {
    id: root
    property StackView stackRef
    readonly property bool activeUi: root.visible
                                     && root.Window.window !== null
                                     && root.Window.window.visible
                                     && root.Window.window.visibility !== Window.Minimized
    readonly property string detailText: {
        const parts = []
        if (App.settings.streakDays > 1)
            parts.push(qsTr("%1-day streak").arg(App.settings.streakDays))
        if (App.breaksUntilLong === 0)
            parts.push(qsTr("next break is long"))
        else if (App.breaksUntilLong > 0)
            parts.push(qsTr("long break after %1").arg(App.breaksUntilLong))
        return parts.length > 0 ? parts.join(" · ") : qsTr("Last 7 days")
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 6

        CircularTimer {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 2
            progress: root.activeUi ? App.progress : 0
            timeText: root.activeUi ? App.formatTime(App.remainingSeconds) : ""
            captionText: App.onBreak ? qsTr("Break — look far away")
                        : App.pausedUntilText !== "" ? qsTr("Paused until %1").arg(App.pausedUntilText)
                        : App.paused ? qsTr("Paused")
                        : App.waitingForCall ? qsTr("Waiting for your call to end")
                        : App.suppressed ? qsTr("Waiting for fullscreen app")
                        : App.offHours ? qsTr("Outside working hours")
                        : qsTr("Until next break")
        }

        Item { Layout.fillHeight: true }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            radius: Theme.radius
            color: Theme.surface
            border.color: Theme.border
            RowLayout {
                anchors.fill: parent
                anchors.margins: 8
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 8
                Column {
                    Layout.fillWidth: true
                    Text {
                        width: parent.width
                        text: qsTr("Today: %1 breaks").arg(App.settings.completedBreaksToday)
                        color: Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: root.detailText
                        color: Theme.textDim
                        font.family: Theme.fontFamily
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }
                }
                WeekBars { Layout.fillHeight: true }
            }
        }

        PillSelector {
            Layout.fillWidth: true
            spacing: 4
            model: App.profiles
            currentValue: App.settings.profile
            onPicked: v => App.settings.profile = v
        }
        WorkStepper { Layout.fillWidth: true }
        BreakStepper { Layout.fillWidth: true }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 2
            spacing: 6
            AccentButton {
                Layout.fillWidth: true
                text: App.paused ? qsTr("Resume") : qsTr("Pause")
                onClicked: App.togglePause()
            }
            IconButton {
                id: pauseMenuButton
                Layout.preferredWidth: 26
                Layout.preferredHeight: 32
                bordered: true
                glyph: "\uE70E"
                glyphSize: 9
                label: qsTr("Pause for")
                onClicked: pauseMenu.opened ? pauseMenu.close() : pauseMenu.open()

                Menu {
                    id: pauseMenu
                    y: -height - 6
                    x: -pauseMenuButton.x     // aligned with the Pause button
                    width: 150
                    padding: 4
                    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
                    background: Rectangle {
                        radius: Theme.radius
                        color: Theme.surface
                        border.color: Theme.border
                    }
                    delegate: MenuItem {
                        id: item
                        implicitHeight: 28
                        contentItem: Text {
                            text: item.text
                            color: Theme.text
                            font.family: Theme.fontFamily
                            font.pixelSize: 12
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: Theme.radius - 2
                            color: item.highlighted ? Theme.surfaceHover : "transparent"
                        }
                    }
                    Action { text: qsTr("30 minutes"); onTriggered: App.pauseFor(30) }
                    Action { text: qsTr("1 hour"); onTriggered: App.pauseFor(60) }
                    Action { text: qsTr("Until tomorrow"); onTriggered: App.pauseUntilTomorrow() }
                }
            }
            GhostButton {
                Layout.fillWidth: true
                text: qsTr("Break now")
                enabled: App.canBreakNow
                onClicked: App.breakNow()
            }
            IconButton {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                bordered: true
                glyph: "\uE713"
                glyphSize: 14
                label: qsTr("Settings")
                onClicked: root.stackRef.push("SettingsView.qml")
            }
        }
    }
}

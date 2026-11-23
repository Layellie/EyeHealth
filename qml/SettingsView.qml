import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

Flickable {
    id: root
    contentHeight: col.implicitHeight
    clip: true

    ColumnLayout {
        id: col
        width: root.width
        spacing: 16

        RowLayout {
            spacing: 8
            GhostButton { text: "←"; onClicked: root.StackView.view.pop() }
            Text {
                text: qsTr("Settings")
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 16
                font.weight: Font.DemiBold
            }
        }

        Text {
            text: qsTr("LANGUAGE")
            color: Theme.textDim
            font.family: Theme.fontFamily
            font.pixelSize: 12
            font.letterSpacing: 0.5
        }
        PillSelector {
            Layout.fillWidth: true
            model: [{ text: "English", value: "en" }, { text: "Türkçe", value: "tr" }]
            currentValue: App.currentLanguage
            onPicked: v => App.setLanguage(v)
        }

        Text {
            text: qsTr("WHEN A FULLSCREEN APP IS ACTIVE")
            color: Theme.textDim
            font.family: Theme.fontFamily
            font.pixelSize: 12
            font.letterSpacing: 0.5
        }
        ColumnLayout {
            spacing: 10
            AppRadio {
                Layout.fillWidth: true
                text: qsTr("Postpone the break silently")
                description: qsTr("The break waits until you leave fullscreen. No interruption at all.")
                checked: App.settings.fullscreenBehavior === 0
                onClicked: App.settings.fullscreenBehavior = 0
            }
            AppRadio {
                Layout.fillWidth: true
                text: qsTr("Play a soft chime only")
                description: qsTr("You hear a short sound when it's time, the break itself waits.")
                checked: App.settings.fullscreenBehavior === 1
                onClicked: App.settings.fullscreenBehavior = 1
            }
            AppRadio {
                Layout.fillWidth: true
                text: qsTr("Show the break anyway")
                description: qsTr("The break overlay appears even over games and videos.")
                checked: App.settings.fullscreenBehavior === 2
                onClicked: App.settings.fullscreenBehavior = 2
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.border }

        AppSwitch {
            Layout.fillWidth: true
            text: qsTr("Chime when a break starts")
            checked: App.settings.chimeEnabled
            onToggled: App.settings.chimeEnabled = checked
        }
        AppSwitch {
            Layout.fillWidth: true
            text: qsTr("Show notice 15s before break")
            checked: App.settings.preBreakNoticeEnabled
            onToggled: App.settings.preBreakNoticeEnabled = checked
        }
        AppSwitch {
            Layout.fillWidth: true
            text: qsTr("Strict mode (no skip during breaks)")
            checked: App.settings.strictMode
            onToggled: App.settings.strictMode = checked
        }
        AppSwitch {
            Layout.fillWidth: true
            text: qsTr("Reset timer after 3 min away")
            checked: App.settings.idleResetEnabled
            onToggled: App.settings.idleResetEnabled = checked
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            AppSwitch {
                Layout.fillWidth: true
                text: qsTr("Start with Windows")
                enabled: !App.portable
                opacity: enabled ? 1.0 : 0.45
                checked: !App.portable && App.settings.startWithWindows
                onToggled: App.settings.startWithWindows = checked
            }
            Text {
                Layout.fillWidth: true
                visible: App.portable
                text: qsTr("Disabled in portable mode")
                color: Theme.textDim
                font.family: Theme.fontFamily
                font.pixelSize: 11
            }
        }
        AppSwitch {
            Layout.fillWidth: true
            text: qsTr("Start minimized to tray")
            checked: App.settings.startMinimized
            onToggled: App.settings.startMinimized = checked
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.border }

        Text {
            text: qsTr("PAUSE BREAKS FOR THESE APPS")
            color: Theme.textDim
            font.family: Theme.fontFamily
            font.pixelSize: 12
            font.letterSpacing: 0.5
        }
        TextField {
            id: exclField
            Layout.fillWidth: true
            text: App.settings.excludedApps
            placeholderText: qsTr("e.g. zoom.exe, teams.exe, obs64.exe")
            placeholderTextColor: Theme.textDim
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 12
            leftPadding: 10
            rightPadding: 10
            topPadding: 7
            bottomPadding: 7
            background: Rectangle {
                radius: Theme.radius
                color: Theme.surface
                border.color: exclField.activeFocus ? Theme.accent : Theme.border
                border.width: 1
            }
            onEditingFinished: App.settings.excludedApps = text
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.border }

        GhostButton {
            Layout.fillWidth: true
            text: qsTr("👁  Eye Health Guide")
            onClicked: root.StackView.view.push("GuideView.qml")
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("EyeHealth v%1 — open source, MIT").arg(App.appVersion)
            color: Theme.textDim
            font.family: Theme.fontFamily
            font.pixelSize: 11
        }
    }
}

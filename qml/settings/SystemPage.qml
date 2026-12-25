import QtQuick
import QtQuick.Layouts
import EyeHealth

SubPage {
    id: root
    title: qsTr("System")

    SectionLabel { text: qsTr("LANGUAGE") }
    PillSelector {
        Layout.fillWidth: true
        model: [{ text: "English", value: "en" }, { text: "Türkçe", value: "tr" }]
        currentValue: App.currentLanguage
        onPicked: v => App.setLanguage(v)
    }

    Divider {}

    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Start with Windows")
        enabled: !App.portable
        checked: !App.portable && App.settings.startWithWindows
        onToggled: App.settings.startWithWindows = checked
    }
    Hint {
        visible: App.portable
        text: qsTr("Disabled in portable mode")
    }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Start minimized to tray")
        checked: App.settings.startMinimized
        onToggled: App.settings.startMinimized = checked
    }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Remaining minutes in the tray icon")
        checked: App.settings.trayMinutes
        onToggled: App.settings.trayMinutes = checked
    }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Keyboard shortcuts everywhere")
        checked: App.settings.hotkeysEnabled
        onToggled: App.settings.hotkeysEnabled = checked
    }
    Hint {
        text: App.hotkeysFailed
              ? qsTr("Another program already uses one of these shortcuts, so it will not work here.")
              : qsTr("Ctrl+Alt+Shift+B: break now\nCtrl+Alt+Shift+P: pause or resume")
    }

    Divider {}

    SectionLabel { text: qsTr("UPDATES") }
    AppSwitch {
        Layout.fillWidth: true
        text: qsTr("Check for updates once a day")
        checked: App.settings.updateCheck
        onToggled: App.settings.updateCheck = checked
    }
    Hint {
        text: !App.settings.updateCheck && App.updateState !== App.UpdateAvailable
              ? qsTr("Off: EyeHealth never goes online. On: it asks GitHub for the latest version number and sends nothing about you.")
            : App.updateState === App.Checking ? qsTr("Checking…")
            : App.updateState === App.UpToDate ? qsTr("You have the latest version.")
            : App.updateState === App.UpdateAvailable ? qsTr("Version %1 is available").arg(App.latestVersion)
            : App.updateState === App.CheckFailed ? qsTr("GitHub could not be reached. EyeHealth will try again later.")
            : ""
    }
    AccentButton {
        Layout.fillWidth: true
        visible: App.updateState === App.UpdateAvailable
        text: qsTr("Open the download page")
        onClicked: App.openReleasePage()
    }
}

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

SubPage {
    id: root
    title: qsTr("Settings")

    component PageRow: NavRow {
        property string page: ""
        Layout.fillWidth: true
        onClicked: root.StackView.view.push(page)
    }

    PageRow {
        glyph: "\uE790"
        text: qsTr("Appearance")
        detail: qsTr("Themes, accent color, OLED protection")
        page: "settings/AppearancePage.qml"
    }
    PageRow {
        glyph: "\uE7B3"
        text: qsTr("Breaks")
        detail: qsTr("Sound, long breaks, eye exercises")
        page: "settings/BreaksPage.qml"
    }
    PageRow {
        glyph: "\uE823"
        text: qsTr("When to remind")
        detail: qsTr("Working hours, calls, fullscreen apps")
        page: "settings/SchedulePage.qml"
    }
    PageRow {
        glyph: "\uEA8F"
        text: qsTr("Small reminders")
        detail: qsTr("Blinking and drinking water")
        page: "settings/RemindersPage.qml"
    }
    PageRow {
        glyph: "\uE770"
        text: qsTr("System")
        detail: App.updateState === App.UpdateAvailable ? qsTr("Version %1 is available").arg(App.latestVersion)
                                                        : qsTr("Language, startup, shortcuts, updates")
        page: "settings/SystemPage.qml"
    }
    PageRow {
        glyph: "\uE82D"
        text: qsTr("Eye Health Guide")
        detail: qsTr("Healthy screen habits")
        page: "GuideView.qml"
    }
    Hint {
        horizontalAlignment: Text.AlignHCenter
        text: qsTr("EyeHealth v%1 — open source, MIT").arg(App.appVersion)
    }
}

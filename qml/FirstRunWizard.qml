import QtQuick
import EyeHealth

Item {
    property var stackRef
    property var homeComponent
    Component.onCompleted: {
        App.settings.firstRunDone = true
        stackRef.replace(homeComponent)
    }
}

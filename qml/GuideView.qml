import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

Flickable {
    id: root
    contentHeight: col.implicitHeight
    clip: true

    component Section: ColumnLayout {
        property string heading: ""
        property string body: ""
        Layout.fillWidth: true
        spacing: 6
        Text {
            text: heading
            color: Theme.accent
            font.family: Theme.fontFamily
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            text: body
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 13
            wrapMode: Text.Wrap
            lineHeight: 1.35
        }
    }

    ColumnLayout {
        id: col
        width: root.width
        spacing: 20

        RowLayout {
            spacing: 8
            GhostButton { text: "←"; onClicked: root.StackView.view.pop() }
            Text {
                text: qsTr("Eye Health Guide")
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 16
                font.weight: Font.DemiBold
            }
        }

        Section {
            heading: qsTr("The 20-20-20 rule")
            body: qsTr("Every 20 minutes, look at something at least 20 feet (about 6 meters) away for at least 20 seconds. This relaxes the focusing muscle inside your eye and is the single most effective habit against digital eye strain.")
        }
        Section {
            heading: qsTr("Blink — really")
            body: qsTr("We normally blink about 15–20 times per minute, but in front of a screen this drops by more than half, which dries the eye surface. Make a habit of slow, complete blinks, especially when reading or gaming.")
        }
        Section {
            heading: qsTr("Screen distance and position")
            body: qsTr("Keep the screen 50–70 cm from your eyes, with its top edge at or slightly below eye level. Looking slightly downward exposes less eye surface and reduces dryness.")
        }
        Section {
            heading: qsTr("Lighting and brightness")
            body: qsTr("Match screen brightness to the room: the screen should not glow like a lamp in a dark room, nor look washed out under sunlight. Avoid light sources reflecting directly on the screen.")
        }
        Section {
            heading: qsTr("Signs of digital eye strain")
            body: qsTr("Burning or stinging eyes, blurred vision at the end of the day, headaches around the forehead, and neck or shoulder pain are typical signs. They usually improve quickly with regular breaks and proper screen setup.")
        }
        Section {
            heading: qsTr("When to see a doctor")
            body: qsTr("If you have persistent pain, double vision, sensitivity to light, or dryness that does not improve with breaks and artificial tears, see an ophthalmologist. This app builds healthy habits — it is not a medical device and does not replace professional advice.")
        }
        Item { height: 8 }
    }
}

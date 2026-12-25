import QtQuick
import QtQuick.Layouts
import EyeHealth

SubPage {
    id: root
    title: qsTr("Eye Health Guide")

    component Section: ColumnLayout {
        id: sec
        property string heading: ""
        property string body: ""
        Layout.fillWidth: true
        Layout.bottomMargin: 8
        spacing: 4
        Text {
            text: sec.heading
            color: Theme.accent
            font.family: Theme.fontFamily
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            text: sec.body
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 12
            wrapMode: Text.Wrap
            lineHeight: 1.25
        }
    }

    Section {
        heading: qsTr("The 20-20-20 rule")
        body: qsTr("Every 20 minutes, look at something about 20 feet (6 meters) away for at least 20 seconds. The 20-20-20 rule is a commonly recommended habit that may help reduce digital eye strain.")
    }
    Section {
        heading: qsTr("Blink — really")
        body: qsTr("Prolonged screen focus may significantly reduce blink frequency and contribute to dry eyes. Make a habit of slow, complete blinks, especially when reading or gaming.")
    }
    Section {
        heading: qsTr("Screen distance and position")
        body: qsTr("Keep the screen 50–70 cm from your eyes, with its top edge at or slightly below eye level. Looking slightly downward exposes less eye surface and may help reduce dryness.")
    }
    Section {
        heading: qsTr("Lighting and brightness")
        body: qsTr("Match screen brightness to the room: the screen should not glow like a lamp in a dark room, nor look washed out under sunlight. Avoid light sources reflecting directly on the screen.")
    }
    Section {
        heading: qsTr("Signs of digital eye strain")
        body: qsTr("Burning or stinging eyes, blurred vision at the end of the day, headaches around the forehead, and neck or shoulder pain can be signs of digital eye strain. They may improve with regular breaks and proper screen setup.")
    }
    Section {
        heading: qsTr("When to see a doctor")
        body: qsTr("If you have persistent pain, double vision, sensitivity to light, or dryness that does not improve with breaks and artificial tears, see an ophthalmologist. EyeHealth is not a medical device and does not replace professional medical advice.")
    }
}

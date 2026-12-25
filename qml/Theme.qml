pragma Singleton
import QtQuick
import EyeHealth

QtObject {
    id: theme

    // Order used by the theme picker.
    readonly property var list: [
        { id: "graphite",  name: qsTr("Graphite") },
        { id: "oledBlack", name: qsTr("OLED Black") },
        { id: "oledWhite", name: qsTr("OLED White") },
        { id: "fullOled",  name: qsTr("Full OLED") },
        { id: "nord",      name: qsTr("Nord") },
        { id: "forest",    name: qsTr("Forest") },
        { id: "amber",     name: qsTr("Amber") },
        { id: "rose",      name: qsTr("Rose") },
        { id: "paper",     name: qsTr("Paper") }
    ]

    // solid:    the break overlay is fully opaque, so black pixels really switch off on OLED panels.
    // outlined: controls are drawn as outlines instead of filled shapes to light as few pixels as possible.
    readonly property var palettes: ({
        graphite:  { bg: "#1e1f22", surface: "#2b2d30", surfaceHover: "#35373b", border: "#393b40", text: "#dfe1e5", textDim: "#9da0a8", accent: "#3069e0", accentText: "#ffffff" },
        oledBlack: { bg: "#000000", surface: "#0e0e10", surfaceHover: "#19191c", border: "#232327", text: "#e8e8ea", textDim: "#8e8e96", accent: "#4c8dff", accentText: "#000000", solid: true },
        oledWhite: { bg: "#ffffff", surface: "#f4f4f5", surfaceHover: "#e8e8ea", border: "#d9d9dd", text: "#0a0a0a", textDim: "#5f5f66", accent: "#111111", accentText: "#ffffff", solid: true },
        fullOled:  { bg: "#000000", surface: "#000000", surfaceHover: "#161616", border: "#2c2c2c", text: "#c8c8c8", textDim: "#838383", accent: "#d0d0d0", accentText: "#000000", solid: true, outlined: true },
        nord:      { bg: "#2e3440", surface: "#3b4252", surfaceHover: "#434c5e", border: "#4c566a", text: "#eceff4", textDim: "#b3bccb", accent: "#88c0d0", accentText: "#1f2530" },
        forest:    { bg: "#121a16", surface: "#1b2620", surfaceHover: "#24332b", border: "#2c3d34", text: "#dfe9e2", textDim: "#94a89b", accent: "#5fbf86", accentText: "#0b1510" },
        amber:     { bg: "#17110b", surface: "#221a11", surfaceHover: "#2e2418", border: "#3a2e1f", text: "#f0dfc6", textDim: "#b09a7c", accent: "#f0a03c", accentText: "#1a1006" },
        rose:      { bg: "#1f1720", surface: "#2b202c", surfaceHover: "#382a3a", border: "#443346", text: "#f1e4ee", textDim: "#b49fb1", accent: "#f08cae", accentText: "#2a0f1b" },
        paper:     { bg: "#f6efe2", surface: "#ece2d0", surfaceHover: "#e2d6c0", border: "#d6c8ae", text: "#3b3226", textDim: "#6d604c", accent: "#9a5b25", accentText: "#ffffff" }
    })
    // Unknown ids (e.g. an edited ini file) fall back to the default theme.
    readonly property var current: palettes[App.activeTheme] ?? palettes.graphite
    readonly property string customAccent: App.settings.accentColor

    // WCAG relative luminance.
    function luminance(c: color): real {
        const linear = v => v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)
        return 0.2126 * linear(c.r) + 0.7152 * linear(c.g) + 0.0722 * linear(c.b)
    }
    // Black or white, whichever reads better on `c`.
    function textOn(c: color): color {
        return luminance(c) > 0.179 ? "#000000" : "#ffffff"
    }
    // Moves a custom accent away from the background until lines and icons in it are visible (3:1).
    function visibleAccent(c: color): color {
        const back = luminance(bg)
        const target = back > 0.179 ? "#000000" : "#ffffff"
        for (let i = 0; i < 12; ++i) {
            const own = luminance(c)
            if ((Math.max(own, back) + 0.05) / (Math.min(own, back) + 0.05) >= 3) break
            c = Qt.tint(c, Qt.alpha(target, 0.12))
        }
        return c
    }

    readonly property color bg: current.bg
    readonly property color surface: current.surface
    readonly property color surfaceHover: current.surfaceHover
    readonly property color border: current.border
    readonly property color text: current.text
    readonly property color textDim: current.textDim
    readonly property color accent: customAccent !== "" ? visibleAccent(customAccent) : current.accent
    readonly property color accentHover: Qt.tint(accent, Qt.alpha(bg, 0.15))
    readonly property color accentText: customAccent !== "" ? textOn(accent) : current.accentText
    readonly property bool outlined: current.outlined === true
    readonly property real overlayOpacity: current.solid === true ? 1.0 : 0.96

    readonly property int radius: 8
    readonly property string fontFamily: "Segoe UI"
    readonly property string iconFont: "Segoe MDL2 Assets"
}

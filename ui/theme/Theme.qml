pragma Singleton
import QtQuick

QtObject {
    // Set by App.qml. next: palette of the new interface. motion: false when Windows animations are off.
    property bool next: false
    property bool motion: true
    readonly property color canvas: next ? "#0c0c0e" : "#101119"
    readonly property color navigation: next ? "#151517" : "#171822"
    readonly property color surface: next ? "#1e1e21" : "#20222f"
    readonly property color raised: next ? "#28282c" : "#292c3c"
    readonly property color line: next ? "#2a2a2e" : "#36394d"
    readonly property color edge: "#3a3a40" // border of what floats above the page (new interface)
    readonly property color accent: "#8c8cff"
    readonly property color accentHover: "#a3a3ff"
    readonly property color accentSurface: next ? "#2b2b4a" : "#30304c"
    readonly property color text: next ? "#f3f3f5" : "#f0f1fa"
    readonly property color secondary: next ? "#b4b4bd" : "#b0b3c8"
    readonly property color muted: "#92929c"
    readonly property color success: "#81d9b1"
    readonly property color danger: next ? "#ff7a80" : "#ffadb5"
    readonly property color kill: "#ff4d5a" // kills on a timeline, in both interfaces
    readonly property color dangerSurface: "#3a1d20"
    // Main action: accent in the classic interface, white in the new one, where the accent only marks time.
    readonly property color primary: next ? "#f3f3f5" : accent
    readonly property color primaryHover: next ? "#d9d9de" : accentHover
    readonly property color primaryDown: next ? "#c4c4cb" : "#7777e0"
    readonly property color primaryText: next ? "#0c0c0e" : "#101119"
    readonly property string font: "Segoe UI"
    readonly property string mono: "Consolas"
    readonly property int radius: 12
    readonly property int radiusSm: 8
    function time(ms) {
        return motion ? ms : 0;
    }
    // Plain-language label for a capture mode stored in the config.
    function sourceLabel(mode) {
        return ({ "display": "Écran entier", "window": "Fenêtre", "game": "Jeu" })[mode] || "Écran entier";
    }

    // 75 -> "1:15", 3725 -> "1:02:05"; tenths optional for editor timecodes.
    function duration(seconds, tenths) {
        var s = Math.max(0, Number(seconds) || 0);
        var whole = Math.floor(s);
        var h = Math.floor(whole / 3600), m = Math.floor(whole % 3600 / 60), sec = whole % 60;
        var text = (h > 0 ? h + ":" + String(m).padStart(2, "0") : m) + ":" + String(sec).padStart(2, "0");
        return tenths ? text + "." + Math.floor((s - whole) * 10) : text;
    }
    function size(bytes) {
        var b = Number(bytes) || 0;
        if (b >= 1073741824)
            return (b / 1073741824).toFixed(1) + " Go";
        if (b >= 1048576)
            return Math.round(b / 1048576) + " Mo";
        return Math.max(1, Math.round(b / 1024)) + " Ko";
    }
    function date(iso) {
        var d = new Date(iso);
        if (isNaN(d.getTime()))
            return "";
        var today = new Date();
        today.setHours(0, 0, 0, 0);
        var days = Math.round((today - new Date(d.getFullYear(), d.getMonth(), d.getDate())) / 86400000);
        var time = Qt.formatTime(d, "HH:mm");
        if (days === 0)
            return "Aujourd'hui " + time;
        if (days === 1)
            return "Hier " + time;
        return d.toLocaleDateString(Qt.locale("fr_FR"), days < 300 ? "d MMM" : "d MMM yyyy") + " " + time;
    }
}

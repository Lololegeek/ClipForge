.pragma library
// French labels shared by the pages of the new interface.
function plural(n, one, many) {
    return n + " " + (n > 1 ? (many || one + "s") : one);
}
function hour(iso) {
    const d = new Date(iso);
    return isNaN(d.getTime()) ? "" : Qt.formatTime(d, "HH:mm");
}
function day(iso) {
    const d = new Date(iso);
    if (isNaN(d.getTime()))
        return "Sans date";
    const start = x => new Date(x.getFullYear(), x.getMonth(), x.getDate()).getTime();
    const now = new Date(), days = Math.round((start(now) - start(d)) / 86400000);
    if (days === 0)
        return "Aujourd'hui";
    if (days === 1)
        return "Hier";
    const text = d.toLocaleDateString(Qt.locale("fr_FR"), d.getFullYear() === now.getFullYear() ? "dddd d MMMM" : "d MMMM yyyy");
    return text.charAt(0).toUpperCase() + text.slice(1);
}
// 75.04 -> "1:15,0"
function clock(seconds) {
    const t = Math.max(0, Math.round(seconds * 10)), m = Math.floor(t / 600), s = Math.floor(t % 600 / 10);
    return m + ":" + String(s).padStart(2, "0") + "," + t % 10;
}
function speed(x) {
    return String(x).replace(".", ",") + "×";
}
function fold(text) {
    return String(text).toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "");
}
function gameName(game) {
    return game || "Sans jeu";
}

.pragma library
// Destinations of the share panel. options is what the exporter understands.
const RATIOS = [
    { value: "source", name: "Original", w: 16, h: 9, r: 0 },
    { value: "9:16", name: "9:16", w: 9, h: 16, r: 9 / 16 },
    { value: "1:1", name: "1:1", w: 1, h: 1, r: 1 },
    { value: "free", name: "Libre", w: 4, h: 3, r: 0 }
];
const TARGETS = [
    { id: "discord", name: "Discord", ext: "MP4", options: { format: "mp4", maxMB: 10, fps: 60 } },
    { id: "youtube", name: "YouTube", ext: "MP4", options: { format: "mp4", height: 1080, fps: 60, crf: 18 } },
    { id: "vertical", name: "Vertical", ext: "MP4", options: { format: "mp4", vertical: true, height: 1920, fps: 60 } },
    { id: "gif", name: "GIF", ext: "GIF", options: { format: "gif", height: 360, fps: 15 } },
    { id: "webp", name: "WebP animé", ext: "WebP", options: { format: "webp", height: 480, fps: 20 } },
    { id: "custom", name: "Personnalisé", ext: "MP4", options: null }
];
function target(id) {
    return TARGETS.find(t => t.id === id) || TARGETS[0];
}
function info(id, ratio, custom) {
    switch (id) {
    case "discord": return "MP4, 10 Mo au maximum";
    case "youtube": return "MP4 1080p, 60 images/s";
    case "vertical": return ratio === "9:16" ? "1080 × 1920, avec ton cadre" : "1080 × 1920, recadré au centre";
    case "gif": return "360p, 15 images/s, sans son";
    case "webp": return "480p, 20 images/s, sans son";
    }
    return (custom.height ? custom.height + "p" : "Taille d'origine") + ", " + custom.fps + " images/s, " + (custom.codec === "hevc" ? "HEVC" : "H.264");
}

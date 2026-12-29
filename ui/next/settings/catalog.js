.pragma library
// Every setting of the new interface. The page and the search are built from this list.
//   key: field of the configuration, or a name handled by get/set · type: seg, select, range, switch, key, text, action
//   options: fixed choices, or the name of a list read from the PC · when(c): shown only if true
//   get(c) / set(value, c): for a row that is not one plain field; set returns the fields to change
const resolutions = [
    { value: 720, name: "720p" }, { value: 1080, name: "1080p" }, { value: 1440, name: "1440p" }, { value: 2160, name: "4K" }, { value: 0, name: "Native" }
];
const widths = { 0: 0, 720: 1280, 1080: 1920, 1440: 2560, 2160: 3840 };

function seconds(v) {
    return v < 60 ? v + " s" : Math.floor(v / 60) + " min" + (v % 60 ? " " + v % 60 : "");
}
function memory(c) {
    return Math.round(c.replaySeconds * c.bitrate / 8000);
}

const SECTIONS = [
    { id: "capture", name: "Capture", rows: [
        { key: "mode", label: "Source", type: "seg", options: [{ value: "display", name: "Écran entier" }, { value: "window", name: "Fenêtre" }, { value: "game", name: "Jeu" }],
          set: (v, c) => ({ mode: v, target: "", audio: c.audio === "process" && v === "display" ? "system" : c.audio }) },
        { key: "target", label: "Écran ou fenêtre", type: "select", options: "targets" },
        { key: "replaySeconds", label: "Durée du replay", type: "range", from: 15, to: 600, step: 15, format: seconds,
          help: c => "Garde environ " + memory(c) + " Mo en mémoire vive.",
          set: (v, c) => {
              const need = Math.ceil(v * c.bitrate / 8000 * 1.2), out = { replaySeconds: v };
              if (c.clipSeconds > v)
                  out.clipSeconds = v;
              if (need > c.memoryMB)
                  out.memoryMB = Math.min(8192, need);
              return out;
          } },
        { key: "clipSeconds", label: "Durée d'un clip", type: "range", from: 15, to: c => c.replaySeconds, step: 15, format: seconds,
          help: "La touche de sauvegarde garde cette durée. Avec Maj en plus, tout le replay est gardé.",
          get: c => c.clipSeconds || c.replaySeconds,
          set: (v, c) => ({ clipSeconds: v >= c.replaySeconds ? 0 : v }) },
        { key: "captureCursor", label: "Montrer le curseur dans les clips", type: "switch" },
        { key: "alwaysReplay", label: "Activer le replay à l'ouverture de ClipForge", type: "switch" },
        { key: "autoCapture", label: "Activer le replay quand un de mes jeux démarre", type: "switch" }
    ] },
    { id: "kills", name: "Kills", rows: [
        { key: "killDetection", label: "Repérer mes kills", type: "switch", help: "Ils apparaissent en rouge sur la barre de lecture des clips. Rien n'est lu dans la mémoire du jeu." },
        { key: "playerNames", label: "Mes pseudos en jeu", type: "text", placeholder: "Pseudo1, Pseudo2", when: c => c.killDetection, help: "killStatus" },
        { key: "killAutoClip", label: "Garder un clip à chaque kill", type: "switch", when: c => c.killDetection, help: "Les kills rapprochés vont dans le même clip. Le replay doit être actif." },
        { key: "killMinimum", label: "À partir de", type: "seg", when: c => c.killDetection && c.killAutoClip, options: [1, 2, 3, 4, 5].map(v => ({ value: v, name: v > 1 ? v + " kills" : "1 kill" })) },
        { key: "killBefore", label: "Garder avant le premier kill", type: "range", from: 3, to: 60, step: 1, format: seconds, when: c => c.killDetection && c.killAutoClip },
        { key: "killAfter", label: "Garder après le dernier kill", type: "range", from: 2, to: 30, step: 1, format: seconds, when: c => c.killDetection && c.killAutoClip },
        { key: "bestOfAuto", label: "Préparer un best-of en quittant le jeu", type: "switch", when: c => c.killDetection, help: "Dès deux kills clippés. La vidéo arrive dans le dossier Exports." },
        { key: "killGames", label: "Jeux pris en charge", type: "info", when: c => c.killDetection, help: "killGames" }
    ] },
    { id: "video", name: "Vidéo", rows: [
        { key: "resolution", label: "Résolution", type: "seg", options: resolutions, help: c => c.height && !resolutions.some(r => r.value === c.height && widths[r.value] === c.width) ? "Actuellement " + c.width + " × " + c.height + "." : "",
          get: c => widths[c.height] === c.width ? c.height : -1, set: v => ({ width: widths[v], height: v }) },
        { key: "fps", label: "Images par seconde", type: "seg", options: [30, 60, 120, 144].map(v => ({ value: v, name: String(v) })) },
        { key: "bitrate", label: "Débit", type: "range", from: 4000, to: 80000, step: 1000, format: v => v / 1000 + " Mbit/s",
          help: c => "Une minute de clip pèse environ " + Math.round(c.bitrate * 60 / 8000) + " Mo.",
          set: (v, c) => {
              const need = Math.ceil(v * c.replaySeconds / 8000 * 1.2);
              return need > c.memoryMB ? { bitrate: v, memoryMB: Math.min(8192, need) } : { bitrate: v };
          } },
        { key: "codec", label: "Codec", type: "seg", options: "codecs", help: c => ({ h264: "Lisible partout.", hevc: "Plus léger, moins compatible.", av1: "Le plus léger, demande une carte récente." })[c.codec], set: v => ({ codec: v, encoder: "auto" }) },
        { key: "encoder", label: "Encodeur", type: "select", options: "encoders" }
    ] },
    { id: "sound", name: "Son", rows: [
        { key: "audio", label: "Son enregistré", type: "seg", options: [{ value: "system", name: "Tout le PC" }, { value: "process", name: "Une application" }, { value: "disabled", name: "Aucun" }] },
        { key: "audioTarget", label: "Application", type: "select", options: "applications", when: c => c.audio === "process" },
        { key: "systemVolume", label: "Volume du son", type: "range", from: 0, to: 2, step: 0.05, format: v => Math.round(v * 100) + " %", when: c => c.audio !== "disabled" },
        { key: "microphone", label: "Micro", type: "select", options: "microphones" },
        { key: "micVolume", label: "Volume du micro", type: "range", from: 0, to: 2, step: 0.05, format: v => Math.round(v * 100) + " %", when: c => c.microphone !== "disabled" },
        { key: "pushToTalk", label: "Appuyer pour parler", type: "switch", when: c => c.microphone !== "disabled",
          help: c => c.micKey ? "Le micro n'enregistre que tant que la touche est maintenue." : "Choisis d'abord une touche micro dans Raccourcis.", enabled: c => !!c.micKey },
        { key: "separateTracks", label: "Séparer le jeu et le micro", type: "switch", help: "Les deux volumes restent réglables dans l'éditeur." },
        { key: "voiceTrack", label: "Séparer aussi Discord du jeu", type: "switch", when: c => c.audio === "system" && c.separateTracks, help: "Les voix de Discord, TeamSpeak ou Mumble ont leur propre volume dans l'éditeur." }
    ] },
    { id: "keys", name: "Raccourcis", rows: [
        { key: "saveKey", label: "Garder le clip", type: "key", shift: false, help: "Avec Maj en plus, tout le replay est gardé." },
        { key: "markerKey", label: "Poser un repère", type: "key", optional: true, help: "Le repère se retrouve sur la timeline du prochain clip." },
        { key: "micKey", label: "Couper le micro, ou parler", type: "key", optional: true, set: v => v ? { micKey: v } : { micKey: 0, pushToTalk: false } },
        { key: "saveSound", label: "Jouer un son quand un clip est gardé", type: "switch" },
        { key: "gameOverlay", label: "Afficher une notification en jeu", type: "switch" }
    ] },
    { id: "storage", name: "Stockage", rows: [
        { key: "clips", label: "Dossier des clips", type: "action", help: c => c.clips, actions: [{ id: "folder", name: "Changer" }, { id: "openFolder", name: "Ouvrir" }] },
        { key: "fileTemplate", label: "Nom des fichiers", type: "text", placeholder: "{jeu} {date} {heure}", help: "Variables : {jeu} {date} {heure}" },
        { key: "gameFolders", label: "Un sous-dossier par jeu", type: "switch" },
        { key: "cleanupGB", label: "Espace maximum", type: "range", from: 0, to: 500, step: 10, format: v => v ? v + " Go" : "Illimité", help: "Au-delà, les plus anciens vont dans la corbeille. Jamais les favoris." },
        { key: "cleanupDays", label: "Supprimer les clips après", type: "range", from: 0, to: 180, step: 10, format: v => v ? v + " jours" : "Jamais", help: "Les favoris ne sont jamais supprimés." },
        { key: "cleanup", label: "Appliquer ces limites maintenant", type: "action", when: c => c.cleanupGB > 0 || c.cleanupDays > 0, actions: [{ id: "cleanup", name: "Nettoyer" }] },
        { key: "highCompression", label: "Compresser les clips en AV1", type: "switch", help: "Environ 2 à 5 fois plus légers, avec une petite perte de qualité. Le travail se fait en arrière-plan." }
    ] },
    { id: "discord", name: "Discord", rows: [
        { key: "discordWebhook", label: "Webhook du salon", type: "text", placeholder: "https://discord.com/api/webhooks/…", help: "Dans Discord : Modifier le salon, Intégrations, Webhooks." },
        { key: "discordAuto", label: "Envoyer chaque nouveau clip", type: "switch", when: c => !!c.discordWebhook },
        { key: "discordPresence", label: "Afficher le jeu que je clippe sur mon profil", type: "switch" }
    ] },
    { id: "general", name: "Général", rows: [
        { key: "newUi", label: "Nouvelle interface", type: "switch", help: "Désactive-la pour revenir à l'ancienne. Tes clips et tes réglages ne changent pas." },
        { key: "intro", label: "Présentation de la nouvelle interface", type: "action", actions: [{ id: "intro", name: "Revoir" }] },
        { key: "autostart", label: "Lancer ClipForge avec Windows", type: "switch" },
        { key: "startMinimized", label: "Démarrer sans ouvrir la fenêtre", type: "switch" },
        { key: "closeToTray", label: "Continuer en arrière-plan à la fermeture", type: "switch" },
        { key: "autoUpdate", label: "Télécharger les mises à jour automatiquement", type: "switch" },
        { key: "update", label: "Version", type: "action", help: "version", actions: [{ id: "update", name: "Rechercher une mise à jour" }] },
        { key: "file", label: "Réglages dans un fichier", type: "action", actions: [{ id: "import", name: "Importer" }, { id: "export", name: "Exporter" }] },
        { key: "report", label: "Rapport de diagnostic", type: "action", help: "Sans mot de passe ni lien Discord.", actions: [{ id: "report", name: "Créer" }] }
    ] }
];

function shown(row, config) {
    return !row.when || row.when(config);
}
// Rows whose label or section matches: [{key, label, section, id}]
function search(matches, config) {
    const out = [];
    for (const s of SECTIONS)
        for (const r of s.rows)
            if (shown(r, config) && matches(r.label + " " + s.name))
                out.push({ key: r.key, label: r.label, section: s.name, id: s.id });
    return out;
}
function sectionOf(key) {
    const s = SECTIONS.find(s => s.rows.some(r => r.key === key));
    return s ? s.id : SECTIONS[0].id;
}
function widthOf(height) {
    return widths[height];
}

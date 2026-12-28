.pragma library
// State of the capture in words, for the top bar and the replay panel.
const TEXT = {
    Idle: "Replay en pause", Initializing: "Démarrage", Buffering: "Replay actif", Saving: "Clip en cours",
    Recording: "Replay actif", Stopping: "Arrêt en cours", Error: "Replay interrompu"
};
function text(state) {
    return TEXT[state] || state;
}
function running(state) {
    return state === "Buffering" || state === "Recording" || state === "Saving";
}
function idle(state) {
    return state === "Idle" || state === "Error";
}

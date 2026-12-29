.pragma library
// Asks for a best-of of these clips; only the ones with a kill count.
function ids(clips) {
    return clips.filter(c => !c.missing && c.kills && c.kills.length).map(c => c.id);
}
function kills(clips) {
    return clips.reduce((n, c) => n + (c.missing || !c.kills ? 0 : c.kills.length), 0);
}

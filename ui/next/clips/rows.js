.pragma library
// Turns the library into the rows of the clip list. A row only holds ids and sizes: what the cards show is
// looked up by id, so marking a favourite never rebuilds the list.
// {kind: "head", key} · {kind: "cards", ids} · {kind: "lead", ids} (one double-size card and its neighbours)

function chunk(ids, columns, rows) {
    for (let i = 0; i < ids.length; i += columns)
        rows.push({ kind: "cards", ids: ids.slice(i, i + columns), key: "" });
}
function key(session) {
    return "s" + session.clips[session.clips.length - 1].id; // the oldest clip: stable while the session grows
}
function fromSessions(sessions, columns) {
    const rows = [];
    for (const s of sessions) {
        rows.push({ kind: "head", ids: [], key: key(s) });
        const ids = s.clips.map(c => c.id), beside = (columns - 2) * 2;
        if (columns > 2 && ids.length > beside) {
            rows.push({ kind: "lead", ids: ids.slice(0, beside + 1), key: "" });
            chunk(ids.slice(beside + 1), columns, rows);
        } else {
            chunk(ids, columns, rows);
        }
    }
    return rows;
}
function fromClips(clips, columns) {
    const rows = [];
    chunk(clips.map(c => c.id), columns, rows);
    return rows;
}

import QtQuick
import "../controls/format.js" as Format
import "rows.js" as Rows

// What the clip pages show: filters, results by session, selection. One instance for the whole interface, so
// the editor can walk through the same list and coming back keeps everything in place.
QtObject {
    id: state
    property string query: ""
    property string game: "*"
    property bool favorites: false
    property int minKills: 0 // clips with at least this many kills
    property string order: "created"
    property int wished: 4  // thumbnail size asked for with the slider
    property int columns: 4 // what the window can show, set by ClipsView
    readonly property bool filtered: query.length > 0 || game !== "*" || favorites || minKills > 0
    readonly property bool bySession: order === "created"

    property var clips: []        // every visible clip, in display order
    property var byId: ({})
    property var sessions: ({})   // row key -> session
    property var latest: null     // most recent session, whatever the filters
    property var totals: ({ count: 0, favorites: 0, bytes: 0, kills: 0 })
    property var games: []        // { game, count }, most clips first
    property var rows: []
    property string shape: ""     // signature of rows: they are replaced only when it changes
    signal aboutToReshape
    signal reshaped

    property var picked: ({})     // selected ids
    readonly property var pickedIds: Object.keys(picked).map(Number)
    property var hidden: ({})     // clips waiting for the end of the "Annuler" delay before going to the recycle bin
    property int hot: 0           // clip under the pointer, on the ruler or in the grid

    property Connections source: Connections {
        target: clipLibrary
        function onEdited() {
            refreshSoon.restart();
        }
    }
    property Timer refreshSoon: Timer {
        interval: 40
        onTriggered: state.refresh()
    }
    onQueryChanged: refreshSoon.restart()
    onGameChanged: refreshSoon.restart()
    onFavoritesChanged: refreshSoon.restart()
    onMinKillsChanged: refreshSoon.restart()
    onOrderChanged: refreshSoon.restart()
    onColumnsChanged: rebuild()
    Component.onCompleted: refresh()
    Component.onDestruction: removeHidden()

    property var groups: []
    function refresh() {
        const present = c => !hidden[c.id];
        count();
        const map = {}, heads = {}, flat = [];
        const keep = (list) => list.filter(present);
        if (bySession) {
            const found = [];
            for (const s of clipLibrary.sessions(query, game, favorites, minKills)) {
                const list = keep(s.clips);
                if (!list.length)
                    continue;
                s.clips = list;
                s.bytes = list.reduce((n, c) => n + c.size, 0);
                s.kills = list.reduce((n, c) => n + c.kills.length, 0);
                s.unsorted = list.filter(c => !c.sorted).length;
                found.push(s);
                heads[Rows.key(s)] = s;
                for (const c of list)
                    flat.push(c);
            }
            groups = found;
        } else {
            for (const c of keep(clipLibrary.browse(query, game, favorites, order, minKills)))
                flat.push(c);
            groups = [];
        }
        for (const c of flat)
            map[c.id] = c;
        byId = map;
        sessions = heads;
        clips = flat;
        const whole = filtered || !bySession ? clipLibrary.sessions("", "*", false) : groups;
        latest = whole.length ? whole[0] : null;
        for (const id of pickedIds)
            if (!map[id])
                toggle(id);
        rebuild();
    }
    // The clips waiting for the recycle bin are already gone for the user.
    function count() {
        const gone = Object.keys(hidden).map(id => clipLibrary.byId(Number(id))).filter(c => c.id), all = clipLibrary.totals();
        totals = {
            count: all.count - gone.length,
            favorites: all.favorites - gone.filter(c => c.favorite).length,
            bytes: all.bytes - gone.reduce((n, c) => n + c.size, 0),
            kills: all.kills - gone.filter(c => c.kills.length).length
        };
        games = clipLibrary.gameList.map(g => ({ game: g.game, count: g.count - gone.filter(c => (c.game || "") === g.game).length })).filter(g => g.count > 0);
    }
    function rebuild() {
        const next = bySession ? Rows.fromSessions(groups, columns) : Rows.fromClips(clips, columns);
        const signature = columns + JSON.stringify(next);
        if (signature === shape)
            return;
        shape = signature;
        aboutToReshape();
        rows = next;
        reshaped();
    }
    function clearFilters() {
        query = "";
        game = "*";
        favorites = false;
        minKills = 0;
    }
    function show(filters) {
        query = filters.query || "";
        game = filters.game === undefined ? "*" : filters.game;
        favorites = !!filters.favorites;
        minKills = filters.minKills || 0;
    }
    function toggle(id) {
        const next = Object.assign({}, picked);
        if (next[id])
            delete next[id];
        else
            next[id] = true;
        picked = next;
    }
    function pickAll() {
        const all = {};
        for (const c of clips)
            all[c.id] = true;
        picked = all;
    }
    function neighbour(id, step) {
        const at = clips.findIndex(c => c.id === id);
        return at < 0 ? null : clips[at + step] || null;
    }

    // Clips leave the list at once but only reach the recycle bin when the delay is over.
    function hide(ids) {
        const next = Object.assign({}, hidden);
        for (const id of ids)
            next[id] = true;
        hidden = next;
        refresh();
    }
    function restore(ids) {
        const next = Object.assign({}, hidden);
        for (const id of ids)
            delete next[id];
        hidden = next;
        refresh();
    }
    function remove(ids) {
        const waiting = ids.filter(id => hidden[id]);
        if (!waiting.length)
            return;
        clipLibrary.removeMany(waiting);
        restore(waiting); // a file still in use could not be deleted: it comes back, and the library says why
    }
    function removeHidden() {
        const ids = Object.keys(hidden).map(Number);
        if (ids.length)
            clipLibrary.removeMany(ids);
    }
}

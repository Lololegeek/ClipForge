.pragma library
// Cutting without losing anything: the pieces always cover the whole source video. A removed piece stays on the
// timeline and can be put back. rank: position of a kept piece in the final video.
// Piece: {a, b, keep, speed, zoom, zoomX, zoomY, rank}
// Segment (what the application stores): {in, out, speed, zoom, zoomX, zoomY}, in export order.
const MIN = 0.3, EPS = 0.001;

function copy(pieces) {
    return pieces.map(p => Object.assign({}, p));
}
function kept(pieces) {
    return pieces.filter(p => p.keep).sort((x, y) => x.rank - y.rank);
}
function length(pieces) {
    return kept(pieces).reduce((n, p) => n + (p.b - p.a) / p.speed, 0);
}
function indexAt(pieces, t) {
    const i = pieces.findIndex(p => t < p.b - EPS);
    return i < 0 ? pieces.length - 1 : i;
}
// Ranks become 0, 1, 2…; neighbouring removed pieces become one; empty ones go away.
function tidy(pieces) {
    const out = [];
    for (const p of pieces) {
        if (p.b - p.a <= EPS)
            continue;
        const last = out[out.length - 1];
        if (last && !last.keep && !p.keep)
            last.b = p.b;
        else
            out.push(p);
    }
    kept(out).forEach((p, i) => p.rank = i);
    return out;
}
// null when two segments overlap: such a project cannot be shown on this timeline.
function fromSegments(segments, duration) {
    const parts = segments.map((s, i) => ({ a: s.in, b: Math.min(s.out, duration), keep: true, speed: s.speed, zoom: s.zoom || 1, zoomX: s.zoomX ?? 0.5, zoomY: s.zoomY ?? 0.5, rank: i })).sort((x, y) => x.a - y.a);
    const out = [];
    let at = 0;
    for (const p of parts) {
        if (p.a < at - 0.05)
            return null;
        p.a = Math.max(p.a, at);
        if (p.a - at > 0.02)
            out.push({ a: at, b: p.a, keep: false, speed: 1, zoom: 1, zoomX: 0.5, zoomY: 0.5, rank: 0 });
        else
            p.a = at;
        out.push(p);
        at = p.b;
    }
    if (duration - at > 0.02)
        out.push({ a: at, b: duration, keep: false, speed: 1, zoom: 1, zoomX: 0.5, zoomY: 0.5, rank: 0 });
    else if (out.length)
        out[out.length - 1].b = duration;
    return tidy(out);
}
function toSegments(pieces) {
    return kept(pieces).map(p => ({ "in": p.a, "out": p.b, speed: p.speed, zoom: p.zoom, zoomX: p.zoomX, zoomY: p.zoomY }));
}
function split(pieces, t) {
    const i = indexAt(pieces, t), p = pieces[i];
    if (!p || t - p.a < MIN || p.b - t < MIN)
        return null;
    const out = copy(pieces);
    out.splice(i, 1, Object.assign({}, p, { b: t }), Object.assign({}, p, { a: t, rank: p.rank + 0.5 }));
    return p.keep ? tidy(out) : out;
}
function setKeep(pieces, i, keep) {
    if (!keep && kept(pieces).length === 1)
        return null;
    const out = copy(pieces);
    out[i].keep = keep;
    if (keep) { // back right after the piece that precedes it in the source
        const before = out.slice(0, i).reverse().find(p => p.keep);
        out[i].rank = before ? before.rank + 0.5 : -1;
        out[i].speed = out[i].zoom = 1;
    }
    return tidy(out);
}
function setSpeed(pieces, i, speed) {
    const out = copy(pieces);
    out[i].speed = speed;
    return out;
}
function setZoom(pieces, i, zoom, x, y) {
    const out = copy(pieces);
    out[i].zoom = zoom;
    out[i].zoomX = x;
    out[i].zoomY = y;
    return out;
}
// Swaps a kept piece with the previous (-1) or next (1) one in the final video.
function shift(pieces, i, step) {
    const out = copy(pieces), other = out.find(p => p.keep && p.rank === out[i].rank + step);
    if (!other)
        return null;
    other.rank = out[i].rank;
    out[i].rank += step;
    return out;
}
// Moves one edge of a kept piece. The piece may get another index: {pieces, index}.
function moveEdge(pieces, i, side, t) {
    const out = copy(pieces), p = out[i], end = pieces[pieces.length - 1].b;
    if (side === "start") {
        const prev = out[i - 1], first = prev ? prev.a + (prev.keep ? MIN : 0) : 0;
        if (first > p.b - MIN) // no room: the edge would run over its neighbour
            return { pieces: pieces, index: i };
        p.a = Math.min(p.b - MIN, Math.max(first, t));
        if (prev)
            prev.b = p.a;
        else if (p.a > EPS)
            out.unshift({ a: 0, b: p.a, keep: false, speed: 1, zoom: 1, zoomX: 0.5, zoomY: 0.5, rank: 0 });
    } else {
        const next = out[i + 1], last = next ? next.b - (next.keep ? MIN : 0) : end;
        if (last < p.a + MIN)
            return { pieces: pieces, index: i };
        p.b = Math.max(p.a + MIN, Math.min(last, t));
        if (next)
            next.a = p.b;
        else if (p.b < end - EPS)
            out.push({ a: p.b, b: end, keep: false, speed: 1, zoom: 1, zoomX: 0.5, zoomY: 0.5, rank: 0 });
    }
    const clean = tidy(out);
    return { pieces: clean, index: clean.findIndex(q => q.keep && Math.abs(q.a - p.a) < EPS) };
}
// Time in the final video of an instant of the source.
function toOutput(pieces, t) {
    const at = pieces[indexAt(pieces, t)];
    let n = 0;
    for (const p of kept(pieces)) {
        if (p === at)
            return n + Math.max(0, t - p.a) / p.speed;
        if (at && !at.keep && p.a > t)
            break;
        n += (p.b - p.a) / p.speed;
    }
    return n;
}
function following(pieces, piece) {
    return kept(pieces).find(p => p.rank === piece.rank + 1) || null;
}

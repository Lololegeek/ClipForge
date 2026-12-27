.pragma library
// Scenes are drawn from a single value t (0 to 1), so they can be paused, replayed and photographed.
function clamp(v) {
    return Math.max(0, Math.min(1, v));
}
// Progress of a move between a and b, slowing down at the end.
function part(t, a, b) {
    const x = clamp((t - a) / (b - a));
    return 1 - Math.pow(1 - x, 3);
}
// Same, with a soft start: for things that travel.
function glide(t, a, b) {
    const x = clamp((t - a) / (b - a));
    return x < 0.5 ? 4 * x * x * x : 1 - Math.pow(-2 * x + 2, 3) / 2;
}
function mix(from, to, k) {
    return from + (to - from) * k;
}
// 1 during a short press starting at a.
function press(t, a, length) {
    return t >= a && t < a + (length || 0.05) ? 1 : 0;
}

.pragma library
// Size of the picture at an instant of a passage {a, b, speed, zoom}: the export draws the same curve
// (zoomFilter in ExportArguments.cpp).
function scale(piece, t) {
    if (!piece || !(piece.zoom > 1) || t < piece.a || t > piece.b)
        return 1;
    const length = (piece.b - piece.a) / piece.speed, ramp = Math.min(0.25, length / 3), at = (t - piece.a) / piece.speed;
    const ease = x => {
        const v = Math.max(0, Math.min(1, x));
        return v * v * (3 - 2 * v);
    };
    return 1 + (piece.zoom - 1) * ease(at / ramp) * ease((length - at) / ramp);
}

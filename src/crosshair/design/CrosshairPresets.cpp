#include "CrosshairPresets.h"
namespace cf {
namespace {
using L = CrosshairLayer;
constexpr QRgb kGreen = 0x00ff8c, kCyan = 0x2ce8ff, kWhite = 0xffffff, kRed = 0xff3b4a, kYellow = 0xffe14a,
               kPink = 0xff5fd2, kOrange = 0xff9a2e, kViolet = 0x9d8cff;
L cross(QRgb color, int size, int thickness, int gap, int outline = 1) {
    L l;
    l.color = QColor(color);
    l.size = size;
    l.thickness = thickness;
    l.gap = gap;
    l.outline = outline;
    return l;
}
L shape(L::Shape kind, QRgb color, int size, int thickness = 2, int gap = 0, int outline = 1) {
    auto l = cross(color, size, thickness, gap, outline);
    l.shape = kind;
    return l;
}
L turned(L l, int degrees) {
    l.rotation = degrees;
    return l;
}
L faded(L l, double opacity) {
    l.opacity = opacity;
    return l;
}
L sides(L l, bool up, bool right, bool down, bool left) {
    l.up = up;
    l.right = right;
    l.down = down;
    l.left = left;
    return l;
}
L moved(L l, int x, int y) {
    l.x = x;
    l.y = y;
    return l;
}
} // namespace
const QVector<CrosshairDesign> &crosshairPresets() {
    static const QVector<CrosshairDesign> list{
        {"std-classique", "Classique", {cross(kGreen, 8, 2, 4)}},
        {"std-point", "Point", {shape(L::Dot, kGreen, 6)}},
        {"std-micro", "Micro", {shape(L::Dot, kCyan, 2)}},
        {"std-serre", "Serré", {cross(kCyan, 5, 2, 2)}},
        {"std-colle", "Petite croix", {cross(kWhite, 5, 2, 0)}},
        {"std-point-croix", "Croix et point", {cross(kWhite, 7, 2, 5), shape(L::Dot, kRed, 2)}},
        {"std-large", "Large", {cross(kYellow, 14, 3, 8)}},
        {"std-fin", "Fil", {cross(kGreen, 18, 1, 6, 0), shape(L::Dot, kGreen, 1, 1, 0, 0)}},
        {"std-t", "En T", {sides(cross(kCyan, 9, 2, 4), false, true, true, true)}},
        {"std-diagonale", "Diagonale", {turned(cross(kPink, 8, 2, 5), 45)}},
        {"std-cercle", "Cercle", {shape(L::Circle, kGreen, 24, 2), shape(L::Dot, kGreen, 2)}},
        {"std-anneau", "Anneau", {shape(L::Circle, kWhite, 12, 2)}},
        {"std-quartiers",
         "Quartiers",
         {turned(shape(L::Circle, kCyan, 30, 3, 40), 45), shape(L::Dot, kWhite, 4)}},
        {"std-orbite", "Orbite", {shape(L::Circle, kViolet, 34, 2, 55), cross(kViolet, 5, 2, 3)}},
        {"std-fusil",
         "Fusil à pompe",
         {faded(shape(L::Circle, kOrange, 56, 2), 0.7), cross(kOrange, 4, 2, 3)}},
        {"std-cible",
         "Cible",
         {shape(L::Circle, kRed, 30, 2), shape(L::Circle, kWhite, 16, 2), shape(L::Dot, kRed, 4)}},
        {"std-crochets", "Crochets", {shape(L::Square, kYellow, 26, 2, 14), shape(L::Dot, kYellow, 2)}},
        {"std-cadre", "Losange", {turned(shape(L::Square, kPink, 14, 2), 45), shape(L::Dot, kWhite, 2)}},
        {"std-chevron", "Chevron", {shape(L::Chevron, kRed, 16, 3)}},
        {"std-paliers",
         "Paliers",
         {shape(L::Chevron, kGreen, 16, 2), faded(shape(L::Chevron, kGreen, 12, 2, 12), 0.8),
          faded(shape(L::Chevron, kGreen, 8, 2, 22), 0.6)}},
        {"std-lunette",
         "Lunette",
         {cross(kWhite, 60, 1, 10, 0), shape(L::Circle, kWhite, 90, 1, 0, 0),
          shape(L::Dot, kRed, 2, 1, 0, 0)}},
        {"std-etoile", "Étoile", {cross(kViolet, 7, 2, 3), faded(turned(cross(kViolet, 4, 2, 5), 45), 0.7)}},
        {"std-double", "Double", {cross(kCyan, 4, 2, 3), faded(cross(kCyan, 8, 2, 12), 0.5)}},
        {"std-ailes",
         "Ailes",
         {sides(cross(kOrange, 12, 3, 6), false, true, false, true), shape(L::Dot, kOrange, 3),
          moved(sides(cross(kOrange, 5, 2, 0), false, false, true, false), 0, 6)}},
    };
    return list;
}
bool isCrosshairPreset(const QString &id) {
    return id.startsWith("std-");
}
} // namespace cf

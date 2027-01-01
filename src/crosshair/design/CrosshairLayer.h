#pragma once
#include <QColor>
#include <QJsonObject>
#include <QString>
namespace cf {
// One shape of a crosshair. Lengths are in real screen pixels, angles in degrees.
struct CrosshairLayer {
    enum Shape { Cross, Dot, Circle, Square, Chevron, Image };
    Shape shape = Cross;
    QColor color = QColor(0, 255, 140);
    double opacity = 1;
    int size =
        8; // length of an arm, diameter of a dot or circle, side of a square, width of a chevron or picture
    int thickness = 2; // unused by dots and pictures
    int gap =
        4; // cross, chevron: distance from the centre; circle: opening in degrees; square: opening in pixels
    int rotation = 0;
    int outline = 1;
    QColor outlineColor = QColor(0, 0, 0);
    int x = 0, y = 0; // moves the shape away from the centre
    bool up = true, right = true, down = true,
         left = true; // arms of the cross, quarters of the circle, sides of the square
    QByteArray image; // PNG, for Image only
    // Only the fields that differ from a new layer are written: share codes stay short.
    QJsonObject json() const;
    static CrosshairLayer fromJson(const QJsonObject &o); // always gives a layer that can be drawn
    bool operator==(const CrosshairLayer &) const = default;
};
} // namespace cf

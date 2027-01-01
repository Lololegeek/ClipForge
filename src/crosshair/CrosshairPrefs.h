#pragma once
#include <QJsonObject>
#include <QMap>
#include <QString>
namespace cf {
// What one game does differently.
struct CrosshairGame {
    static inline const QString kNone = QStringLiteral("none");
    QString name;
    QString design;   // id of a crosshair, kNone, or empty for the usual one
    int x = 0, y = 0; // offset from the middle of the game, in pixels
    bool operator==(const CrosshairGame &) const = default;
};
struct CrosshairPrefs {
    bool enabled = false;
    bool hideOnAim = false; // hidden while the right button is held: most games have their own sight then
    int hotkey = 0;         // shows or hides it in game, 0 = none (see hotkey::make)
    int x = 0, y = 0;       // offset for the games without settings of their own
    QString current = QStringLiteral("std-classique");
    QMap<QString, CrosshairGame> games; // lower-case path of the executable -> its settings
    QJsonObject json() const;
    static CrosshairPrefs
    fromJson(const QJsonObject &o); // a wrong field takes its default, the others are kept
};
} // namespace cf

#pragma once
#include "CrosshairPrefs.h"
#include <QPoint>
#include <QRect>
namespace cf {
// The window the player is in.
struct FrontWindow {
    QString executable; // empty: the desktop, or a program Windows does not let us name
    QRect area;         // its picture on the screen, in real pixels, without title bar or borders
    bool fullscreen = false;
    bool game = false;
};
struct CrosshairChoice {
    enum Why { Shown, Off, NoGame, OffHere, Unclear, Forbidden };
    Why why = Off;
    QString design; // id, when shown
    QPoint centre;  // corner shared by the four middle pixels of the crosshair
};
// Which crosshair to draw, and where. Nothing here reads the PC: every case is tested.
CrosshairChoice chooseCrosshair(const CrosshairPrefs &prefs, const FrontWindow &front);
} // namespace cf

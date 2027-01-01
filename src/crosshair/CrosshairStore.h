#pragma once
#include "CrosshairPrefs.h"
#include "design/CrosshairDesign.h"
namespace cf {
// The crosshairs of the user and their settings, in a file of their own: a problem there cannot touch the
// capture.
class CrosshairStore {
  public:
    static constexpr int kMaxDesigns = 200;
    CrosshairPrefs prefs;
    // Reads the file. One that is not JSON is set aside instead of being written over.
    explicit CrosshairStore(const QString &file);
    bool save(QString *error = nullptr) const;
    const QVector<CrosshairDesign> &designs() const {
        return designs_;
    }                                                     // made by the user, newest first
    const CrosshairDesign *find(const QString &id) const; // presets included
    CrosshairDesign current() const;                      // never empty
    // Adds the crosshair, or replaces the one with its id. A preset is never replaced: a copy is added. Gives
    // the id, empty when the list is full.
    QString put(CrosshairDesign design);
    // Games and settings that used it go back to the usual one.
    bool remove(const QString &id);

  private:
    QString file_;
    QVector<CrosshairDesign> designs_;
};
} // namespace cf

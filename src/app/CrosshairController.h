#pragma once
#include "crosshair/overlay/CrosshairOverlay.h"
#include "hotkeys/ToggleHotkey.h"
#include <QVariantList>
#include <QVariantMap>
namespace cf {
// What the crosshair page asks for. In QML a crosshair is a map: {id, name, layers: [{shape, color, size…}]},
// see CrosshairLayer; `builtin` tells the ready-made ones.
class CrosshairController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList mine READ mine NOTIFY designsChanged)
    Q_PROPERTY(QVariantList presets READ presets CONSTANT)
    Q_PROPERTY(QVariantMap current READ current NOTIFY changed)
    Q_PROPERTY(QVariantMap prefs READ prefs NOTIFY changed) // enabled, hideOnAim, hotkey, x, y, current
    Q_PROPERTY(QVariantList games READ games NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
  public:
    using GameTest = CrosshairOverlay::GameTest;
    // active: false in the tests of the interface, where nothing may appear over the screen or take a key.
    CrosshairController(const QString &data, GameTest isGame, bool active, QObject *parent = nullptr);
    QVariantList mine() const;
    QVariantList presets() const;
    QVariantMap current() const;
    QVariantMap prefs() const;
    // Games with settings of their own: {executable, name, design, x, y, forbidden, caution}.
    QVariantList games() const;
    QString status() const; // why it is or is not shown, in a sentence; empty when there is nothing to say
    Q_INVOKABLE QVariantMap find(const QString &id) const;
    Q_INVOKABLE bool update(const QVariantMap &changes); // some of the fields of prefs
    Q_INVOKABLE void use(const QString &id);
    Q_INVOKABLE QString save(const QVariantMap &design); // gives its id, empty if it could not be kept
    Q_INVOKABLE bool remove(const QString &id);
    // rule: {name, design, x, y}; design: id, "none", or "" for the usual one.
    Q_INVOKABLE void setGame(const QString &executable, const QVariantMap &rule);
    Q_INVOKABLE void removeGame(const QString &executable);
    Q_INVOKABLE QString caution(const QString &executable) const;
    Q_INVOKABLE void copyCode(const QVariantMap &design);
    // The crosshair of a code, without keeping it. Empty when the text is not one.
    Q_INVOKABLE QVariantMap readCode(const QString &text) const;
    Q_INVOKABLE QString clipboard() const;
    // Asks for a picture: {image, size} for a layer, empty if cancelled.
    Q_INVOKABLE QVariantMap chooseImage();
    Q_INVOKABLE QVariantMap readImage(const QString &file); // same, for a file or its url
    // Makes a crosshair of each picture and uses the last one. Gives how many were added.
    Q_INVOKABLE int importImages(const QStringList &files);
    Q_INVOKABLE int chooseImages(); // importImages, after asking for the files
    Q_INVOKABLE void tryOut();
  signals:
    void changed();
    void designsChanged();
    void statusChanged();
    void noticed(QString text, bool error);

  private:
    CrosshairStore store_;
    CrosshairOverlay overlay_;
    ToggleHotkey hotkey_;
    bool active_;
    void toggle();
    bool keep(); // writes the file, then refreshes the screen and the page
    bool registerKey();
};
} // namespace cf

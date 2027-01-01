#include "CrosshairStore.h"
#include "design/CrosshairPresets.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUuid>
namespace cf {
CrosshairStore::CrosshairStore(const QString &file) : file_(file) {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly))
        return;
    QJsonParseError error;
    const auto o = QJsonDocument::fromJson(f.readAll(), &error).object();
    f.close();
    if (error.error != QJsonParseError::NoError) {
        QFile::remove(file + ".bad");
        QFile::rename(file, file + ".bad");
        return;
    }
    prefs = CrosshairPrefs::fromJson(o);
    for (const auto &entry : o["designs"].toArray()) {
        const auto d = CrosshairDesign::fromJson(entry.toObject());
        if (!d.id.isEmpty() && !d.layers.isEmpty() && !find(d.id) && designs_.size() < kMaxDesigns)
            designs_ << d;
    }
}
bool CrosshairStore::save(QString *error) const {
    auto o = prefs.json();
    QJsonArray list;
    for (const auto &d : designs_)
        list << d.json();
    o["designs"] = list;
    QDir().mkpath(QFileInfo(file_).absolutePath());
    QSaveFile f(file_);
    if (f.open(QIODevice::WriteOnly) && f.write(QJsonDocument(o).toJson()) >= 0 && f.commit())
        return true;
    if (error)
        *error = f.errorString();
    return false;
}
const CrosshairDesign *CrosshairStore::find(const QString &id) const {
    for (const auto *list : {&designs_, &crosshairPresets()})
        for (const auto &d : *list)
            if (d.id == id)
                return &d;
    return nullptr;
}
CrosshairDesign CrosshairStore::current() const {
    const auto *d = find(prefs.current);
    return d ? *d : crosshairPresets().first();
}
QString CrosshairStore::put(CrosshairDesign design) {
    for (auto &d : designs_)
        if (d.id == design.id) {
            d = design;
            return d.id;
        }
    if (designs_.size() >= kMaxDesigns)
        return {};
    design.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    designs_.prepend(design);
    return design.id;
}
bool CrosshairStore::remove(const QString &id) {
    const auto gone = designs_.removeIf([&](const CrosshairDesign &d) { return d.id == id; });
    if (!gone)
        return false;
    if (prefs.current == id)
        prefs.current = CrosshairPrefs().current;
    // Empty means "the usual one", which would turn it on where the player had to ask for it.
    for (auto &g : prefs.games)
        if (g.design == id)
            g.design.clear();
    return true;
}
} // namespace cf

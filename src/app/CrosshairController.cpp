#include "CrosshairController.h"
#include "crosshair/CrosshairCaution.h"
#include "crosshair/design/CrosshairCode.h"
#include "crosshair/design/CrosshairImage.h"
#include "crosshair/design/CrosshairPresets.h"
#include "hotkeys/GlobalHotkeys.h"
#include <QClipboard>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QUrl>
#include <utility>
namespace cf {
namespace {
const QString kPictures = QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp *.gif)");
const QString kFull = QStringLiteral("%1 viseurs au maximum : supprimes-en un d'abord.");
QVariantMap map(const CrosshairDesign &d) {
    auto m = d.json().toVariantMap();
    m["builtin"] = isCrosshairPreset(d.id);
    return m;
}
CrosshairDesign design(const QVariantMap &m) {
    return CrosshairDesign::fromJson(QJsonObject::fromVariantMap(m));
}
QVariantList maps(const QVector<CrosshairDesign> &designs) {
    QVariantList list;
    for (const auto &d : designs)
        list << map(d);
    return list;
}
} // namespace
CrosshairController::CrosshairController(const QString &data, GameTest isGame, bool active, QObject *parent)
    : QObject(parent), store_(data + "/crosshairs.json"), overlay_(store_, std::move(isGame)),
      active_(active) {
    connect(&overlay_, &CrosshairOverlay::stateChanged, this, &CrosshairController::statusChanged);
    connect(&hotkey_, &ToggleHotkey::pressed, this, &CrosshairController::toggle);
    if (!active_)
        return;
    registerKey();
    overlay_.refresh();
}
QVariantList CrosshairController::mine() const {
    return maps(store_.designs());
}
QVariantList CrosshairController::presets() const {
    return maps(crosshairPresets());
}
QVariantMap CrosshairController::current() const {
    return map(store_.current());
}
QVariantMap CrosshairController::find(const QString &id) const {
    const auto *d = store_.find(id);
    return d ? map(*d) : QVariantMap();
}
QVariantMap CrosshairController::prefs() const {
    auto o = store_.prefs.json();
    o.remove("games");
    o["current"] = store_.current().id;
    return o.toVariantMap();
}
QVariantList CrosshairController::games() const {
    QVariantList list;
    for (auto it = store_.prefs.games.begin(); it != store_.prefs.games.end(); ++it) {
        const auto caution = crosshairCaution(it.key());
        list << QVariantMap{{"executable", it.key()},
                            {"name", it->name},
                            {"design", it->design},
                            {"x", it->x},
                            {"y", it->y},
                            {"forbidden", caution.level == CrosshairCaution::Forbidden},
                            {"caution", caution.text}};
    }
    return list;
}
QString CrosshairController::caution(const QString &executable) const {
    return crosshairCaution(executable).text;
}
QString CrosshairController::status() const {
    const auto caution = crosshairCaution(overlay_.game());
    switch (overlay_.state()) {
    case CrosshairChoice::Forbidden:
        return caution.text;
    case CrosshairChoice::Unclear:
        return "Éteint dans " + caution.game + " : ajoute le jeu dans « Par jeu » pour décider.";
    case CrosshairChoice::OffHere:
        return "Éteint dans le dernier jeu ouvert, comme demandé dans « Par jeu ».";
    default:
        return {};
    }
}
bool CrosshairController::update(const QVariantMap &changes) {
    auto o = store_.prefs.json();
    for (const auto *key : {"enabled", "hideOnAim", "hotkey", "x", "y", "current"})
        if (changes.contains(key))
            o[QLatin1String(key)] = QJsonValue::fromVariant(changes[key]);
    const int before = store_.prefs.hotkey;
    store_.prefs = CrosshairPrefs::fromJson(o);
    if (store_.prefs.hotkey != before && !registerKey()) {
        store_.prefs.hotkey = before;
        registerKey();
        emit changed(); // the field shows the old key again
        return false;
    }
    return keep();
}
bool CrosshairController::registerKey() {
    const int key = store_.prefs.hotkey;
    if (!active_ || hotkey_.set(key))
        return true;
    emit noticed(hotkey::name(key) + " est déjà utilisée : choisis un autre raccourci pour le viseur.", true);
    return false;
}
void CrosshairController::toggle() {
    store_.prefs.enabled = !store_.prefs.enabled;
    keep();
}
bool CrosshairController::keep() {
    QString error;
    const bool ok = store_.save(&error);
    if (!ok)
        emit noticed("Viseurs non enregistrés : " + error, true);
    if (active_)
        overlay_.refresh();
    emit changed();
    return ok;
}
void CrosshairController::use(const QString &id) {
    if (!store_.find(id))
        return;
    store_.prefs.current = id;
    keep();
}
QString CrosshairController::save(const QVariantMap &values) {
    const auto d = design(values);
    if (d.layers.isEmpty()) {
        emit noticed("Ajoute au moins une forme à ton viseur.", true);
        return {};
    }
    const auto id = store_.put(d);
    if (id.isEmpty()) {
        emit noticed(kFull.arg(CrosshairStore::kMaxDesigns), true);
        return {};
    }
    emit designsChanged();
    return keep() ? id : QString();
}
bool CrosshairController::remove(const QString &id) {
    if (!store_.remove(id))
        return false;
    emit designsChanged();
    return keep();
}
void CrosshairController::setGame(const QString &executable, const QVariantMap &rule) {
    if (executable.isEmpty())
        return;
    auto o = store_.prefs.json();
    auto games = o["games"].toObject();
    games[executable.toLower()] = QJsonObject::fromVariantMap(rule);
    o["games"] = games;
    store_.prefs = CrosshairPrefs::fromJson(o);
    keep();
}
void CrosshairController::removeGame(const QString &executable) {
    if (store_.prefs.games.remove(executable.toLower()))
        keep();
}
void CrosshairController::copyCode(const QVariantMap &values) {
    QGuiApplication::clipboard()->setText(crosshairCode(design(values)));
    emit noticed("Code du viseur copié.", false);
}
QVariantMap CrosshairController::readCode(const QString &text) const {
    const auto d = crosshairFromCode(text);
    return d ? map(*d) : QVariantMap();
}
QString CrosshairController::clipboard() const {
    return QGuiApplication::clipboard()->text();
}
QVariantMap CrosshairController::chooseImage() {
    const auto file = QFileDialog::getOpenFileName(nullptr, "Choisir une image", {}, kPictures);
    return file.isEmpty() ? QVariantMap() : readImage(file);
}
QVariantMap CrosshairController::readImage(const QString &file) {
    const QUrl url(file);
    QString error;
    const auto picture = importCrosshairImage(url.isLocalFile() ? url.toLocalFile() : file, &error);
    if (!picture.png.isEmpty())
        return {{"image", QString::fromLatin1(picture.png.toBase64())}, {"size", picture.size}};
    emit noticed(error, true);
    return {};
}
int CrosshairController::importImages(const QStringList &files) {
    int added = 0;
    QString last;
    for (const auto &file : files) {
        auto layer = readImage(file);
        if (layer.isEmpty())
            continue;
        layer["shape"] = "image";
        const QUrl url(file);
        const auto name = QFileInfo(url.isLocalFile() ? url.toLocalFile() : file).completeBaseName();
        const auto id = store_.put(design({{"name", name}, {"layers", QVariantList{layer}}}));
        if (id.isEmpty()) {
            emit noticed(kFull.arg(CrosshairStore::kMaxDesigns), true);
            break;
        }
        last = id;
        ++added;
    }
    if (!added)
        return 0;
    store_.prefs.current = last;
    emit designsChanged();
    if (keep())
        emit noticed(added > 1 ? QString("%1 viseurs ajoutés.").arg(added) : "Viseur ajouté.", false);
    return added;
}
int CrosshairController::chooseImages() {
    return importImages(QFileDialog::getOpenFileNames(nullptr, "Importer des viseurs", {}, kPictures));
}
void CrosshairController::tryOut() {
    if (active_)
        overlay_.tryOut(mainScreenCentre());
}
} // namespace cf

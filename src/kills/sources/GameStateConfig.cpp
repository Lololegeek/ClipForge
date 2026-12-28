#include "GameStateConfig.h"
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QUuid>
namespace cf::gamestate {
namespace {
const QString kFile = "gamestate_integration_clipforge.cfg";
struct Place {
    QString game, folder;
};
const QList<Place> &places() {
    static const QList<Place> list{{"Counter-Strike Global Offensive/game/csgo/cfg", ""}, {"dota 2 beta/game/dota/cfg", "/gamestate_integration"}};
    return list;
}
QStringList files(const QStringList &libraries) {
    QStringList out;
    for (const auto &library : libraries)
        for (const auto &place : places())
            if (const QString cfg = library + "/steamapps/common/" + place.game; QFileInfo(cfg).isDir())
                out << cfg + place.folder + "/" + kFile;
    return out;
}
QString contents(const QString &token) {
    return QString("\"ClipForge\"\n{\n"
                   " \"uri\" \"http://127.0.0.1:%1\"\n \"timeout\" \"5.0\"\n \"buffer\" \"0.1\"\n \"throttle\" \"0.1\"\n \"heartbeat\" \"30.0\"\n"
                   " \"auth\"\n {\n  \"token\" \"%2\"\n }\n"
                   " \"data\"\n {\n  \"provider\" \"1\"\n  \"map\" \"1\"\n  \"player\" \"1\"\n  \"player_id\" \"1\"\n  \"player_state\" \"1\"\n"
                   "  \"player_match_stats\" \"1\"\n }\n}\n")
        .arg(kPort)
        .arg(token);
}
QString read(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}
} // namespace

QStringList parseLibraries(const QString &vdf) {
    static const QRegularExpression path(R"re("path"\s+"([^"]+)")re");
    QStringList out;
    for (auto it = path.globalMatch(vdf); it.hasNext();)
        out << QDir::fromNativeSeparators(it.next().captured(1).replace("\\\\", "\\"));
    return out;
}
QStringList steamLibraries() {
    const QString steam = QSettings(R"(HKEY_CURRENT_USER\Software\Valve\Steam)", QSettings::NativeFormat).value("SteamPath").toString();
    if (steam.isEmpty())
        return {};
    auto list = parseLibraries(read(steam + "/steamapps/libraryfolders.vdf"));
    if (list.isEmpty())
        list << QDir::fromNativeSeparators(steam);
    return list;
}
QString install(const QStringList &libraries) {
    // The token stays the same from one start to the next: a running game only reads the file once.
    static const QRegularExpression saved(R"re("token"\s+"([0-9a-f]{32})")re");
    const auto targets = files(libraries);
    QString token;
    for (const auto &path : targets)
        if (token.isEmpty())
            token = saved.match(read(path)).captured(1);
    if (token.isEmpty())
        token = QUuid::createUuid().toString(QUuid::Id128);
    const QString text = contents(token);
    for (const auto &path : targets) {
        if (read(path) == text)
            continue;
        QDir().mkpath(QFileInfo(path).absolutePath());
        QSaveFile f(path);
        if (!f.open(QIODevice::WriteOnly) || f.write(text.toUtf8()) < 0 || !f.commit())
            qWarning().noquote() << "Game State Integration file not written:" << path << f.errorString();
    }
    return token;
}
void remove(const QStringList &libraries) {
    for (const auto &path : files(libraries))
        if (read(path).startsWith("\"ClipForge\"") && !QFile::remove(path))
            qWarning().noquote() << "Game State Integration file not removed:" << path;
}
} // namespace cf::gamestate

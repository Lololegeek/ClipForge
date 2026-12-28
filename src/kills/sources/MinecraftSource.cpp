#include "MinecraftSource.h"
#include "kills/KillText.h"
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QStringDecoder>
namespace cf {
namespace {
constexpr int kInterval = 500;
constexpr int kSearchEvery = 20; // ticks between two looks for a newer log
QString textOf(const QByteArray &bytes) {
    QStringDecoder utf8(QStringDecoder::Utf8);
    const QString text = utf8(bytes);
    return utf8.hasError() ? QString::fromLocal8Bit(bytes) : text; // older versions write in the Windows encoding
}
} // namespace

MinecraftSource::MinecraftSource(QObject *parent, QStringList logs) : KillSource(parent), logs_(std::move(logs)) {
    timer_.setInterval(kInterval);
    connect(&timer_, &QTimer::timeout, this, &MinecraftSource::poll);
}
QStringList MinecraftSource::logFiles() {
    const QString roaming = QDir::fromNativeSeparators(qEnvironmentVariable("APPDATA")), home = QDir::homePath();
    QStringList files{roaming + "/.minecraft/logs/latest.log"};
    // One folder per instance in these launchers.
    for (const auto &[root, inside] : {std::pair{roaming + "/ModrinthApp/profiles", ""}, std::pair{home + "/curseforge/minecraft/Instances", ""},
                                       std::pair{roaming + "/PrismLauncher/instances", "/.minecraft"},
                                       std::pair{roaming + "/PrismLauncher/instances", "/minecraft"}})
        for (const auto &instance : QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot))
            files << root + "/" + instance + inside + "/logs/latest.log";
    return files;
}
void MinecraftSource::start() {
    ticks_ = 0;
    timer_.start();
    poll();
}
void MinecraftSource::stop() {
    timer_.stop();
    file_.close();
    file_.setFileName({});
    rest_.clear();
    user_.clear();
}
void MinecraftSource::follow(const QString &path) {
    file_.close();
    file_.setFileName(path);
    rest_.clear();
    user_.clear();
    if (!file_.open(QIODevice::ReadOnly))
        return;
    // The player's name is in the first lines; what was said before is not in the replay.
    for (int i = 0; i < 400 && user_.isEmpty() && !file_.atEnd(); ++i)
        user_ = minecraftUser(textOf(file_.readLine()));
    file_.seek(file_.size());
}
void MinecraftSource::poll() {
    if (ticks_++ % kSearchEvery == 0) {
        QFileInfo newest;
        for (const auto &path : logs_.isEmpty() ? logFiles() : logs_) {
            const QFileInfo info(path);
            if (info.exists() && (!newest.exists() || info.lastModified() > newest.lastModified()))
                newest = info;
        }
        if (newest.exists() && newest.filePath() != file_.fileName())
            follow(newest.filePath());
    }
    if (!file_.isOpen())
        return;
    if (file_.size() < file_.pos()) // a new session starts the log again
        follow(file_.fileName());
    rest_ += file_.readAll();
    for (qsizetype end; (end = rest_.indexOf('\n')) >= 0; rest_.remove(0, end + 1)) {
        const QString line = textOf(rest_.left(end)).trimmed();
        if (const QString user = minecraftUser(line); !user.isEmpty())
            user_ = user;
        else if (minecraftKill(line, names_ + (user_.isEmpty() ? QStringList() : QStringList{user_})))
            emit killed(QDateTime::currentMSecsSinceEpoch() - kInterval / 2);
    }
}
} // namespace cf

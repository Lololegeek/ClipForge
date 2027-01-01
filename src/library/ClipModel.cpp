#include "ClipModel.h"
#include "ClipPath.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QUrl>
namespace cf {
ClipModel::ClipModel(QString path, QObject *p) : QAbstractListModel(p) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    db_ = QSqlDatabase::addDatabase("QSQLITE", "clips");
    db_.setDatabaseName(path);
    if (!db_.open())
        return;
    QSqlQuery q(db_);
    q.exec("PRAGMA journal_mode=WAL");
    q.exec("PRAGMA busy_timeout=3000");
    q.exec("CREATE TABLE IF NOT EXISTS clips(id INTEGER PRIMARY KEY,path TEXT UNIQUE NOT NULL,name "
           "TEXT,thumbnail TEXT,duration REAL,size INTEGER,created TEXT,game TEXT DEFAULT '',favorite "
           "INTEGER DEFAULT 0,tags TEXT DEFAULT '')");
    q.exec("CREATE INDEX IF NOT EXISTS clips_created ON clips(created DESC)");
    // Schema versions live in PRAGMA user_version: 0 = 0.7 and earlier, 1 = marker positions (0.8),
    // 2 = no NULL game (1.1.1).
    int version = 0;
    if (q.exec("PRAGMA user_version") && q.next())
        version = q.value(0).toInt();
    if (version < 1) {
        // A database already carrying the column (made before versioning) fails this harmlessly.
        q.exec("ALTER TABLE clips ADD COLUMN markers TEXT DEFAULT ''");
        q.exec("PRAGMA user_version=1");
    }
    if (version < 2) {
        // Clips saved with no detected game used to be stored as NULL, which the "Sans jeu" filter (game='')
        // never matched: the list showed a count but no clip.
        q.exec("UPDATE clips SET game='' WHERE game IS NULL");
        q.exec("PRAGMA user_version=2");
    }
    if (version < 3) { // 3 = clips already reviewed in the quick sort (1.4)
        q.exec("ALTER TABLE clips ADD COLUMN sorted INTEGER DEFAULT 0");
        q.exec("PRAGMA user_version=3");
    }
    if (version < 4) { // 4 = positions of the player's kills (1.4)
        q.exec("ALTER TABLE clips ADD COLUMN kills TEXT DEFAULT ''");
        q.exec("PRAGMA user_version=4");
    }
    if (version < 5) { // 5 = every kill seen, for the statistics (1.6)
        db_.transaction();
        createKillLog();
        q.exec("PRAGMA user_version=5");
        db_.commit();
    }
    reload();
}
ClipModel::~ClipModel() {
    db_.close();
    db_ = QSqlDatabase();
    QSqlDatabase::removeDatabase("clips");
}
bool ClipModel::isOpen() const {
    return db_.isOpen();
}
QString ClipModel::error() const {
    return db_.lastError().text();
}
int ClipModel::rowCount(const QModelIndex &p) const {
    return p.isValid() ? 0 : int(rows_.size());
}
int ClipModel::count() const {
    return total_;
}
QHash<int, QByteArray> ClipModel::roleNames() const {
    return {{Id, "clipId"},           {Name, "clipName"},     {Path, "filePath"}, {Url, "fileUrl"},
            {Thumbnail, "thumbnail"}, {Duration, "duration"}, {Size, "fileSize"}, {Created, "created"},
            {Game, "game"},           {Favorite, "favorite"}, {Tags, "tags"},     {Missing, "missing"},
            {Markers, "markers"},     {Kills, "kills"}};
}
QVariant ClipModel::data(const QModelIndex &i, int r) const {
    if (i.row() < 0 || i.row() >= rows_.size())
        return {};
    const auto &v = rows_[i.row()];
    switch (r) {
    case Id:
        return v["id"];
    case Name:
        return v["name"];
    case Path:
        return v["path"];
    case Url:
        return QUrl::fromLocalFile(v["path"].toString());
    case Thumbnail:
        return QUrl::fromLocalFile(v["thumbnail"].toString());
    case Duration:
        return v["duration"];
    case Size:
        return v["size"];
    case Created:
        return v["created"];
    case Game:
        return v["game"];
    case Favorite:
        return v["favorite"].toBool();
    case Tags:
        return v["tags"];
    case Missing:
        return v["missing"];
    case Markers:
        return QJsonDocument::fromJson(v["markers"].toString().toUtf8()).array().toVariantList();
    case Kills:
        return QJsonDocument::fromJson(v["kills"].toString().toUtf8()).array().toVariantList();
    default:
        return {};
    }
}
const QString ClipModel::kKillCount = "COALESCE(json_array_length(NULLIF(kills,'')),0)";
QString ClipModel::orderBy(const QString &order) {
    if (order == "kills")
        return " ORDER BY " + kKillCount + " DESC, created DESC, id DESC";
    if (order == "name")
        return " ORDER BY name COLLATE NOCASE ASC, id DESC";
    // Only known columns reach the query.
    return " ORDER BY " + (order == "duration" || order == "size" ? order : QString("created")) + " DESC, id DESC";
}
QString ClipModel::where() const {
    return " WHERE (name LIKE :search ESCAPE '!' OR game LIKE :search ESCAPE '!' OR tags LIKE :search ESCAPE '!')" +
           QString(favorites_ ? " AND favorite=1" : "") + QString(game_.isNull() ? "" : " AND game=:game") +
           (minKills_ > 0 ? " AND " + kKillCount + ">=" + QString::number(minKills_) : QString());
}
QString ClipModel::pattern() const {
    return likePattern(search_);
}
QString ClipModel::likePattern(QString s) {
    // Typed % and _ are literal characters, not SQL wildcards.
    s.replace("!", "!!").replace("%", "!%").replace("_", "!_");
    return "%" + s + "%";
}
int ClipModel::rowOf(int id) const {
    for (int i = 0; i < rows_.size(); ++i)
        if (rows_[i]["id"].toInt() == id)
            return i;
    return -1;
}
void ClipModel::patch(int row, const QVariantMap &values, const QList<int> &roles) {
    emit edited();
    if (row < 0 || row >= rows_.size())
        return;
    for (auto it = values.begin(); it != values.end(); ++it)
        rows_[row][it.key()] = it.value();
    emit dataChanged(index(row), index(row), roles);
}
QHash<QString, qint64> ClipModel::knownFiles() const {
    QHash<QString, qint64> known;
    QSqlQuery q(db_);
    if (q.exec("SELECT path,size FROM clips WHERE thumbnail IS NOT NULL AND thumbnail<>''"))
        while (q.next())
            known.insert(clipPathKey(q.value(0).toString()), q.value(1).toLongLong());
    return known;
}
int ClipModel::idOf(const QString &path) const {
    QSqlQuery q(db_);
    q.prepare("SELECT id FROM clips WHERE path=?");
    q.addBindValue(path);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    const QString wanted = clipPathKey(path);
    if (q.exec("SELECT id,path FROM clips"))
        while (q.next())
            if (clipPathKey(q.value(1).toString()) == wanted)
                return q.value(0).toInt();
    return -1;
}
QVariantMap ClipModel::byPath(const QString &path) const {
    QVariantMap m;
    QSqlQuery q(db_);
    const int id = idOf(path);
    q.prepare("SELECT * FROM clips WHERE id=?");
    q.addBindValue(id);
    if (id < 0 || !q.exec() || !q.next())
        return m;
    auto r = q.record();
    for (int i = 0; i < r.count(); ++i)
        m[r.fieldName(i)] = q.value(i);
    m["missing"] = !QFileInfo::exists(m["path"].toString());
    return m;
}
void ClipModel::filter(QString s, QString o, bool f, int minKills) {
    search_ = s;
    order_ = o;
    favorites_ = f;
    minKills_ = minKills;
    reload();
}
void ClipModel::filterGame(QString game) {
    // A null string shows every game; an empty one the clips without a detected game.
    game_ = game == "*" ? QString() : game.isNull() ? QString("") : game;
    reload();
}
QVariantList ClipModel::gameList() const {
    QVariantList games;
    QSqlQuery q(db_);
    if (q.exec("SELECT game,COUNT(*) FROM clips GROUP BY game ORDER BY COUNT(*) DESC, game ASC"))
        while (q.next())
            games << QVariantMap{{"game", q.value(0).toString()}, {"count", q.value(1).toInt()}};
    return games;
}
QString ClipModel::gameOf(QString path) const {
    QSqlQuery q(db_);
    q.prepare("SELECT game FROM clips WHERE id=?");
    q.addBindValue(idOf(path));
    return q.exec() && q.next() ? q.value(0).toString() : QString();
}
void ClipModel::reload() {
    beginResetModel();
    rows_.clear();
    QSqlQuery q(db_);
    q.prepare("SELECT COUNT(*) FROM clips" + where());
    q.bindValue(":search", pattern());
    if (!game_.isNull())
        q.bindValue(":game", game_);
    total_ = q.exec() && q.next() ? q.value(0).toInt() : 0;
    endResetModel();
    fetchMore({});
    emit countChanged();
    emit edited();
}
bool ClipModel::canFetchMore(const QModelIndex &p) const {
    return !p.isValid() && rows_.size() < total_;
}
void ClipModel::fetchMore(const QModelIndex &p) {
    if (p.isValid())
        return;
    QSqlQuery q(db_);
    q.prepare("SELECT * FROM clips" + where() + orderBy(order_) + " LIMIT 100 OFFSET :offset");
    q.bindValue(":search", pattern());
    if (!game_.isNull())
        q.bindValue(":game", game_);
    q.bindValue(":offset", rows_.size());
    if (!q.exec())
        return;
    QVector<QVariantMap> page;
    while (q.next()) {
        QVariantMap m;
        auto r = q.record();
        for (int i = 0; i < r.count(); ++i)
            m[r.fieldName(i)] = q.value(i);
        // Cached once per fetch: data() runs on every repaint and must not touch the disk.
        m["missing"] = !QFileInfo::exists(m["path"].toString());
        page << m;
    }
    if (page.isEmpty())
        return;
    int start = int(rows_.size());
    beginInsertRows({}, start, start + int(page.size()) - 1);
    rows_ += page;
    endInsertRows();
}
QVariantList ClipModel::playlist() const {
    QVariantList list;
    QSqlQuery q(db_);
    q.prepare("SELECT * FROM clips" + where() + " ORDER BY created ASC");
    q.bindValue(":search", pattern());
    if (!game_.isNull())
        q.bindValue(":game", game_);
    if (!q.exec())
        return list;
    while (q.next()) {
        QVariantMap m;
        auto r = q.record();
        for (int i = 0; i < r.count(); ++i)
            m[r.fieldName(i)] = q.value(i);
        if (QFileInfo::exists(m["path"].toString()))
            list << m;
    }
    return list;
}
QVariantMap ClipModel::get(int i) const {
    return i >= 0 && i < rows_.size() ? rows_[i] : QVariantMap{};
}
void ClipModel::upsert(const QVariantMap &clip) {
    QVariantMap m = clip;
    QSqlQuery q(db_);
    // The same file under another spelling updates its clip instead of adding a second one.
    q.prepare("SELECT path FROM clips WHERE id=?");
    q.addBindValue(idOf(m["path"].toString()));
    if (q.exec() && q.next())
        m["path"] = q.value(0);
    q.prepare("INSERT INTO clips(path,name,duration,size,created,game,markers,kills) "
              "VALUES(:path,:name,:duration,:size,:created,COALESCE(:game,''),:markers,:kills) "
              "ON CONFLICT(path) DO UPDATE SET "
              "duration=excluded.duration,size=excluded.size,"
              "markers=CASE WHEN excluded.markers<>'' THEN excluded.markers ELSE markers END,"
              "kills=CASE WHEN excluded.kills<>'' THEN excluded.kills ELSE kills END");
    for (auto key : QStringList{"path", "name", "duration", "size", "created", "game"})
        q.bindValue(":" + key, m.value(key));
    for (auto key : QStringList{"markers", "kills"})
        q.bindValue(":" + key, m.value(key).toString());
    if (!q.exec()) {
        emit failure(q.lastError().text());
        return;
    }
    for (int i = 0; i < rows_.size(); ++i)
        if (rows_[i]["path"] == m.value("path")) {
            QVariantMap values{{"duration", m.value("duration")}, {"size", m.value("size")}, {"missing", false}};
            for (auto key : QStringList{"markers", "kills"})
                if (!m.value(key).toString().isEmpty())
                    values[key] = m.value(key);
            patch(i, values, {Duration, Size, Missing, Markers, Kills});
            return;
        }
    reload();
}
void ClipModel::setThumbnail(QString p, QString t) {
    QSqlQuery q(db_);
    const int id = idOf(p);
    q.prepare("UPDATE clips SET thumbnail=? WHERE id=?");
    q.addBindValue(t);
    q.addBindValue(id);
    if (!q.exec())
        return;
    patch(rowOf(id), {{"thumbnail", t}}, {Thumbnail});
}
bool ClipModel::favorite(int id, bool v) {
    QSqlQuery q(db_);
    q.prepare("UPDATE clips SET favorite=? WHERE id=?");
    q.addBindValue(v);
    q.addBindValue(id);
    bool ok = q.exec();
    if (ok && favorites_ && !v)
        reload();
    else if (ok)
        patch(rowOf(id), {{"favorite", v}}, {Favorite});
    return ok;
}
bool ClipModel::tags(int id, QString t) {
    QSqlQuery q(db_);
    q.prepare("UPDATE clips SET tags=? WHERE id=?");
    q.addBindValue(t.left(512));
    q.addBindValue(id);
    bool ok = q.exec();
    if (ok)
        patch(rowOf(id), {{"tags", t.left(512)}}, {Tags});
    return ok;
}
bool ClipModel::rename(int id, QString name) {
    if (name.trimmed().isEmpty() || name.contains(QRegularExpression("[<>:\"/\\\\|?*]")))
        return false;
    QSqlQuery q(db_);
    q.prepare("SELECT path FROM clips WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || !q.next())
        return false;
    auto old = q.value(0).toString();
    QFileInfo fi(old);
    auto path = fi.absolutePath() + "/" + name.trimmed() + "." + fi.suffix();
    if (!QFile::rename(old, path)) {
        emit failure("Renommage impossible : fichier utilisé ou nom déjà présent.");
        return false;
    }
    q.prepare("UPDATE clips SET path=?,name=? WHERE id=?");
    q.addBindValue(path);
    q.addBindValue(name.trimmed());
    q.addBindValue(id);
    bool ok = q.exec();
    if (ok && order_ != "name")
        patch(rowOf(id), {{"path", path}, {"name", name.trimmed()}, {"missing", false}}, {Path, Url, Name, Missing});
    else
        reload();
    return ok;
}
bool ClipModel::remove(int id, bool trash) {
    QSqlQuery q(db_);
    q.prepare("SELECT path FROM clips WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || !q.next())
        return false;
    auto p = q.value(0).toString();
    if (QFileInfo::exists(p) && !(trash ? QFile::moveToTrash(p) : QFile::remove(p))) {
        emit failure("Impossible de supprimer le fichier. Fermez son lecteur.");
        return false;
    }
    q.prepare("DELETE FROM clips WHERE id=?");
    q.addBindValue(id);
    bool ok = q.exec();
    int row = rowOf(id);
    if (ok && row >= 0) {
        beginRemoveRows({}, row, row);
        rows_.remove(row);
        endRemoveRows();
        --total_;
        emit countChanged();
        emit edited();
    } else if (ok)
        reload();
    return ok;
}
int ClipModel::favoriteMany(QVariantList ids, bool value) {
    int done = 0;
    for (const auto &id : ids)
        done += QSqlQuery(db_).exec(QString("UPDATE clips SET favorite=%1 WHERE id=%2").arg(value ? 1 : 0).arg(id.toInt()));
    reload();
    return done;
}
int ClipModel::tagMany(QVariantList ids, QString tag) {
    tag = tag.trimmed();
    if (tag.isEmpty())
        return 0;
    int done = 0;
    for (const auto &id : ids) {
        QSqlQuery q(db_);
        q.prepare("SELECT tags FROM clips WHERE id=?");
        q.addBindValue(id.toInt());
        if (!q.exec() || !q.next())
            continue;
        // Tags are comma separated; adding one keeps the existing ones and never duplicates it.
        QStringList tags;
        for (const auto &t : q.value(0).toString().split(',', Qt::SkipEmptyParts))
            tags << t.trimmed();
        if (!tags.contains(tag, Qt::CaseInsensitive))
            tags << tag;
        done += this->tags(id.toInt(), tags.join(", "));
    }
    return done;
}
int ClipModel::removeMany(QVariantList ids) {
    int done = 0;
    for (const auto &id : ids)
        done += remove(id.toInt());
    return done;
}
int ClipModel::cleanup(qint64 maxBytes, int maxDays) {
    if (maxBytes <= 0 && maxDays <= 0)
        return 0;
    struct Entry {
        int id;
        qint64 size;
        QString created;
        bool favorite;
    };
    QVector<Entry> all;
    qint64 total = 0;
    QSqlQuery q(db_);
    if (!q.exec("SELECT id,size,created,favorite FROM clips ORDER BY created ASC"))
        return 0;
    while (q.next()) {
        all.push_back({q.value(0).toInt(), q.value(1).toLongLong(), q.value(2).toString(), q.value(3).toBool()});
        total += all.back().size;
    }
    const QString limit =
        maxDays > 0 ? QDateTime::currentDateTime().addDays(-maxDays).toString(Qt::ISODateWithMs) : QString();
    int removed = 0;
    for (const auto &e : all) {
        if (e.favorite)
            continue;
        const bool tooOld = !limit.isEmpty() && e.created < limit;
        const bool overQuota = maxBytes > 0 && total > maxBytes;
        if (!tooOld && !overQuota)
            continue;
        if (remove(e.id)) {
            total -= e.size;
            ++removed;
        }
    }
    return removed;
}
bool ClipModel::moveFile(QString from, QString to, qint64 size) {
    // Same clip in a new file (a .cfclip replacing its MP4): id, favourite, tags, markers and thumbnail stay.
    QSqlQuery q(db_);
    const int id = idOf(from);
    q.prepare("UPDATE clips SET path=?,size=? WHERE id=?");
    q.addBindValue(to);
    q.addBindValue(size);
    q.addBindValue(id);
    if (!q.exec() || q.numRowsAffected() != 1)
        return false;
    patch(rowOf(id), {{"path", to}, {"size", size}, {"missing", false}}, {Path, Url, Size, Missing});
    return true;
}
} // namespace cf

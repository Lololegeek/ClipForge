// Read side of the new interface: whole result sets as maps, independent of the paged, filtered list model.
#include "ClipModel.h"
#include "Sessions.h"
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSqlQuery>
#include <QSqlRecord>
#include <algorithm>
namespace cf {
namespace {
QVariantMap rowOfQuery(const QSqlQuery &q) {
    QVariantMap m;
    const auto r = q.record();
    for (int i = 0; i < r.count(); ++i)
        m[r.fieldName(i)] = q.value(i);
    for (const auto *key : {"markers", "kills"})
        m[key] = QJsonDocument::fromJson(m[key].toString().toUtf8()).array().toVariantList();
    m["favorite"] = m["favorite"].toBool();
    m["missing"] = !QFileInfo::exists(m["path"].toString());
    return m;
}
} // namespace

QVariantList ClipModel::browse(QString search, QString game, bool favorites, QString order, int minKills) const {
    QString sql = "SELECT * FROM clips WHERE (name LIKE :s ESCAPE '!' OR game LIKE :s ESCAPE '!' OR tags LIKE :s ESCAPE '!')";
    if (favorites)
        sql += " AND favorite=1";
    if (game != "*")
        sql += " AND COALESCE(game,'')=:g";
    if (minKills > 0)
        sql += " AND " + kKillCount + ">=" + QString::number(minKills);
    sql += orderBy(order);
    QSqlQuery q(db_);
    q.prepare(sql);
    q.bindValue(":s", likePattern(search.trimmed()));
    if (game != "*")
        q.bindValue(":g", game.isNull() ? QString("") : game);
    QVariantList list;
    if (q.exec())
        while (q.next())
            list << rowOfQuery(q);
    return list;
}
QVariantList ClipModel::sessions(QString search, QString game, bool favorites, int minKills) const {
    return groupSessions(browse(search, game, favorites, "created", minKills));
}
QVariantMap ClipModel::byId(int id) const {
    QSqlQuery q(db_);
    q.prepare("SELECT * FROM clips WHERE id=?");
    q.addBindValue(id);
    return q.exec() && q.next() ? rowOfQuery(q) : QVariantMap{};
}
QVariantMap ClipModel::totals() const {
    QSqlQuery q(db_);
    if (!q.exec("SELECT COUNT(*),COALESCE(SUM(favorite),0),COALESCE(SUM(size),0),COALESCE(SUM(" + kKillCount + ">0),0) FROM clips") || !q.next())
        return {{"count", 0}, {"favorites", 0}, {"bytes", 0}, {"kills", 0}};
    return {{"count", q.value(0).toInt()}, {"favorites", q.value(1).toInt()}, {"bytes", q.value(2).toLongLong()}, {"kills", q.value(3).toInt()}};
}
bool ClipModel::setMarkers(int id, QVariantList seconds) {
    std::sort(seconds.begin(), seconds.end(),
              [](const QVariant &a, const QVariant &b) { return a.toDouble() < b.toDouble(); });
    const QString json =
        seconds.isEmpty() ? QString("")
                          : QString::fromUtf8(QJsonDocument(QJsonArray::fromVariantList(seconds)).toJson(QJsonDocument::Compact));
    QSqlQuery q(db_);
    q.prepare("UPDATE clips SET markers=? WHERE id=?");
    q.addBindValue(json);
    q.addBindValue(id);
    if (!q.exec() || q.numRowsAffected() != 1)
        return false;
    patch(rowOf(id), {{"markers", json}}, {Markers});
    return true;
}
bool ClipModel::markSorted(QVariantList ids) {
    bool any = false;
    for (const auto &id : ids) {
        QSqlQuery q(db_);
        q.prepare("UPDATE clips SET sorted=1 WHERE id=? AND COALESCE(sorted,0)=0");
        q.addBindValue(id.toInt());
        any |= q.exec() && q.numRowsAffected() > 0;
    }
    if (any)
        emit edited();
    return any;
}
} // namespace cf

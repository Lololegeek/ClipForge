#pragma once
#include <QAbstractListModel>
#include <QSqlDatabase>
#include <QVariantMap>
namespace cf {
class ClipModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QVariantList gameList READ gameList NOTIFY countChanged)
    Q_PROPERTY(QString gameFilter READ gameFilter NOTIFY countChanged)
  public:
    enum Role {
        Id = Qt::UserRole + 1,
        Name,
        Path,
        Url,
        Thumbnail,
        Duration,
        Size,
        Created,
        Game,
        Favorite,
        Tags,
        Missing,
        Markers,
        Kills
    };
    explicit ClipModel(QString database, QObject *p = nullptr);
    ~ClipModel();
    int rowCount(const QModelIndex &p = {}) const override;
    QVariant data(const QModelIndex &, int) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool canFetchMore(const QModelIndex &p) const override;
    void fetchMore(const QModelIndex &p) override;
    int count() const;
    bool isOpen() const;
    QString error() const;
    // order: created, duration, size, name or kills. minKills: 0 for every clip.
    Q_INVOKABLE void filter(QString search, QString order = "created", bool favorites = false, int minKills = 0);
    Q_INVOKABLE void filterGame(QString game);
    QString gameFilter() const {
        return game_;
    }
    // Games present in the library with their clip count, most clips first.
    QVariantList gameList() const;
    // Files are found whatever the case and slashes of their path, here and below (see ClipPath.h).
    // Game recorded for a clip file, empty when unknown.
    QString gameOf(QString path) const;
    Q_INVOKABLE int favoriteMany(QVariantList ids, bool value);
    Q_INVOKABLE int tagMany(QVariantList ids, QString tag);
    Q_INVOKABLE int removeMany(QVariantList ids);
    // Moves the oldest non-favourite clips to the recycle bin until both limits hold (0 = no limit).
    int cleanup(qint64 maxBytes, int maxDays);
    Q_INVOKABLE QVariantMap get(int index) const;
    // Every clip matching the current filter whose file still exists, oldest first (slideshow).
    Q_INVOKABLE QVariantList playlist() const;
    Q_INVOKABLE bool favorite(int id, bool value);
    Q_INVOKABLE bool rename(int id, QString name);
    Q_INVOKABLE bool tags(int id, QString tags);
    Q_INVOKABLE bool remove(int id, bool trash = true);
    void upsert(const QVariantMap &);
    void setThumbnail(QString path, QString image);
    // Points a clip at its new file and size; false when no clip has the old path.
    bool moveFile(QString from, QString to, qint64 size);
    void reload();
    // clipPathKey -> size of the clips that already have a thumbnail.
    QHash<QString, qint64> knownFiles() const;
    // The library row of a file, whatever the search filter shows; empty when the file is not in the library.
    QVariantMap byPath(const QString &path) const;
    // ----- Library browser of the new interface (ClipBrowser.cpp): independent of the filter above. -----
    // game: "*" for every game, "" for clips without one. order and minKills: see filter().
    // Each clip is its row with `markers` and `kills` as lists of seconds and `missing`.
    Q_INVOKABLE QVariantList browse(QString search, QString game, bool favorites, QString order = "created", int minKills = 0) const;
    // The same clips by play session, newest first (see groupSessions).
    Q_INVOKABLE QVariantList sessions(QString search, QString game, bool favorites, int minKills = 0) const;
    Q_INVOKABLE QVariantMap byId(int id) const;
    // {count, favorites, bytes, kills} (kills: clips with at least one) over the whole library.
    Q_INVOKABLE QVariantMap totals() const;
    Q_INVOKABLE bool setMarkers(int id, QVariantList seconds);
    // A sorted clip has been kept or opened: the quick sort does not propose it again.
    Q_INVOKABLE bool markSorted(QVariantList ids);
    // ----- Kill history (KillStats.cpp) -----
    // Keeps a kill for the statistics; false when it was already there.
    bool logKill(qint64 at, const QString &game);
    // See summarizeKills; also {clip}: the best clip of the last 7 days.
    Q_INVOKABLE QVariantMap killStats() const;
  signals:
    void countChanged();
    void edited(); // any clip was added, changed or removed, whether or not the filtered list shows it
    void failure(QString message);

  private:
    QSqlDatabase db_;
    QVector<QVariantMap> rows_;
    QString search_, order_ = "created", game_;
    bool favorites_ = false;
    int minKills_ = 0;
    int total_ = 0;
    void createKillLog();
    QString where() const;
    QString pattern() const;
    static QString likePattern(QString search);
    // SQL: kills of a clip, and the end of a query that sorts clips.
    static const QString kKillCount;
    static QString orderBy(const QString &order);
    int rowOf(int id) const;
    // Id of the clip stored in this file; -1 when there is none.
    int idOf(const QString &path) const;
    void patch(int row, const QVariantMap &values, const QList<int> &roles);
};
} // namespace cf

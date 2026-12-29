#pragma once
#include "ExportOptions.h"
#include "editor/EditProject.h"
#include <QObject>
#include <QProcess>
#include <QQueue>
#include <QSet>
namespace cf {
class MediaJobs : public QObject {
    Q_OBJECT
  public:
    MediaJobs(QString tools, QString cache, QObject *p = nullptr);
    ~MediaJobs();
    void import(QString path, QString game = {}, bool priority = false);
    bool exportVideo(EditProject p, QString destination, ExportOptions options);
    // Keeps only the last `seconds` of a saved replay (stream copy, so the cut lands on a keyframe).
    void trimTail(QString path, double seconds);
    void snapshot(QString source, double seconds, QString destination);
    // Re-encodes a copy of a clip under maxMB (for Discord). Runs beside exports; emits shrunk().
    void shrink(QString source, double seconds, double maxMB, QString destination);
    bool busy() const {
        return exporter_ != nullptr;
    }
    int pendingImports() const {
        return int(queue_.size());
    }
    void cancelExport();
  signals:
    void imported(QVariantMap data);
    void thumbnail(QString path, QString image);
    void failure(QString message);
    void exportProgress(double progress);
    void exported(QString path);
    void exportBusy(bool value);
    void trimmed(QString path);
    void snapshotReady(QString path);
    void shrunk(QString source, QString destination, bool ok);

  private:
    struct Import {
        QString path, game;
    };
    QString tools_, cache_;
    QQueue<Import> queue_;
    QSet<QString> pending_;
    static constexpr int kParallelJobs = 3;
    int active_ = 0;
    QProcess *exporter_ = nullptr;
    QString exportTemp_, exportTexts_; // partial file, folder of the pictures of the texts
    bool exportCancelled_ = false;
    void next();
    void endExport();
    void run(Import job);
    QString tool(QString name) const;
};
} // namespace cf

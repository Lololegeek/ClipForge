#pragma once
#include "archive/Packer.h"
#include <QMutex>
#include <QObject>
#include <QQueue>
#include <QThread>
#include <QWaitCondition>
#include <atomic>
namespace cf {
// Background queue that turns new replays into .cfclip files and .cfclip files into MP4 exports, one job at
// a time on its own thread. AV1 encodes run at idle priority with half the processor threads.
class ClipPacker : public QObject {
    Q_OBJECT
  public:
    ClipPacker(QString tools, QString tempDir, QObject *parent = nullptr);
    ~ClipPacker() override;
    void pack(const QString &mp4, const QString &game, bool highCompression);
    void exportMp4(const QString &clip, const QString &destination);
    bool busyWith(const QString &path) const;

  signals:
    void packed(QString source, QString archive, qint64 before, qint64 after, QString note);
    void packFailed(QString source, QString message);
    void exported(QString clip, QString mp4);
    void exportFailed(QString clip, QString message);

  private:
    struct Job {
        bool pack = true;
        QString source, destination, game;
        bool highCompression = false;
    };
    QString tools_, temp_;
    mutable QMutex mutex_;
    QWaitCondition wake_;
    QQueue<Job> queue_;
    QString current_;
    bool stop_ = false;
    std::atomic_bool cancel_{false};
    QThread *thread_ = nullptr;
    // Probed once, on the worker thread, the first time high compression is asked for.
    bool probed_ = false, opus_ = false;
    QString av1_;
    void loop();
    void runJob(const Job &job);
    QString tool(const QString &name) const;
};
} // namespace cf

#pragma once
#include <QHash>
#include <QObject>
#include <QProcess>
#include <QSet>
#include <QTemporaryDir>
#include <QVariantList>
#include <memory>
namespace cf {
// Pictures and sound shape of a clip for the new interface, made only when something asks for them:
// a 4×3 sheet of frames (hover preview, film on the timeline) and the audio peaks (waveform).
// One FFmpeg at a time, single-threaded and below normal priority: a game may be running.
class ClipPreviews : public QObject {
    Q_OBJECT
  public:
    static constexpr int kColumns = 4, kRows = 3, kFrames = kColumns * kRows, kPeaks = 240;
    ClipPreviews(QString tools, QString cache, QObject *parent = nullptr);
    ~ClipPreviews();
    // URL of the frame sheet when it is ready; otherwise "" and stripReady() follows.
    Q_INVOKABLE QString strip(QString path, double duration);
    // kPeaks values from 0 to 1 when known; otherwise [] and peaksReady() follows (nothing for a silent file).
    Q_INVOKABLE QVariantList peaks(QString path);
    static QVariantList peaksOf(const QByteArray &pcm16);
  signals:
    void stripReady(QString path, QString url);
    void peaksReady(QString path, QVariantList values);

  private:
    struct Job {
        QString path;
        double duration = 0;
        bool sound = false;
    };
    QString tools_, cache_;
    QList<Job> queue_; // newest request first: the clip under the pointer matters more than the one just left
    QHash<QString, QVariantList> peaks_;
    QSet<QString> failed_; // unreadable clips are not tried again until the next launch
    std::unique_ptr<QTemporaryDir> frames_;
    QProcess *process_ = nullptr;
    Job current_;
    QString sheetFor(const QString &path) const;
    void push(const Job &job);
    void next();
    void finish(bool ok);
    bool compose(const QString &sheet) const;
    void prune() const;
};
} // namespace cf

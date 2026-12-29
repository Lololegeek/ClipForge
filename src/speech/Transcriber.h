#pragma once
#include "SpeechWords.h"
#include <QObject>
#include <QPointer>
#include <atomic>
#include <memory>
class QProcess;
namespace cf {
// Listens to a video with whisper.cpp's Parakeet engine, in a separate low-priority process: on the graphics card
// when there is one, otherwise, or if it fails there, on the processor.
class Transcriber : public QObject {
    Q_OBJECT
  public:
    struct Request {
        QString source;
        QVector<QVector<int>> tracks; // audio tracks to listen to; the next ones are tried when nobody speaks
        double from = 0, to = 0;      // seconds of the source
    };
    // modelFolder also holds the working files: the engine only understands plain names, relative to it.
    Transcriber(QString tools, QString modelFolder, QObject *parent = nullptr);
    ~Transcriber();
    bool busy() const {
        return busy_;
    }
    double progress() const {
        return progress_;
    }
    // The part being listened to runs on the graphics card.
    bool onGpu() const {
        return onGpu_;
    }
    void start(const Request &request);
    void cancel();
  signals:
    void changed();
    void finished(QVector<cf::SpokenWord> words);
    void failed(QString error);

  private:
    QString tools_, folder_;
    Request request_;
    bool busy_ = false, onGpu_ = false;
    bool gpuAllowed_ = true; // false after a failure, until ClipForge is restarted
    double progress_ = 0;
    QPointer<QProcess> process_;
    std::shared_ptr<std::atomic_bool> stopped_;
    QString work() const;
    QProcess *process(const QString &program, const QStringList &arguments);
    void setProgress(double value);
    void listen();
    void cut();
    void transcribe(const QVector<struct SpeechPart> &parts);
    void heard(const QVector<SpokenWord> &words);
    void end();
    void fail(const QString &error);
};
} // namespace cf

#pragma once
#include "SpeechModel.h"
#include "Transcriber.h"
namespace cf {
// Automatic subtitles as the interface sees them: the model first, then the transcription, with one state.
class SubtitleMaker : public QObject {
    Q_OBJECT
    // "idle", "downloading", "checking" or "listening"
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(bool onGpu READ onGpu NOTIFY changed)
    Q_PROPERTY(bool installed READ installed NOTIFY changed)
    Q_PROPERTY(int sizeMB READ sizeMB CONSTANT)
    Q_PROPERTY(QString error READ error NOTIFY changed)
  public:
    SubtitleMaker(QString tools, QString folder, QObject *parent = nullptr);
    QString state() const;
    double progress() const;
    bool installed() const {
        return model_.installed();
    }
    bool onGpu() const {
        return transcriber_.onGpu();
    }
    int sizeMB() const {
        return int((model_.size() + 500000) / 1000000);
    }
    QString error() const {
        return error_;
    }
    bool busy() const {
        return state() != "idle";
    }
    // Downloads the model when it is missing, then listens to the clip.
    void make(const Transcriber::Request &request);
    // The clip was closed: listening stops, a download goes on for the next clip.
    void forget();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void removeModel();
  signals:
    void changed();
    void finished(QVector<cf::SpokenWord> words);

  private:
    SpeechModel model_;
    Transcriber transcriber_;
    Transcriber::Request request_;
    QString error_;
    void fail(const QString &error);
};
} // namespace cf

#pragma once
#include "FrameGrabber.h"
#include "settings/Settings.h"
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <atomic>
#include <obs.h>
namespace cf {
class ObsEngine : public QObject {
    Q_OBJECT
  public:
    explicit ObsEngine(QString runtime, QString config);
    ~ObsEngine();
  public slots:
    void initialize();
    void start(cf::Settings settings);
    void stop();
    void saveReplay();
    void toggleRecording();
    void setMicMuted(bool muted);
    void stats();
    // Pictures of a few regions of what is being captured (fractions of it); answered by frames().
    void grab(QList<QRectF> regions);
    void shutdown();
  signals:
    void ready(QVariantList encoders, QVariantList sources, QVariantList microphones);
    void state(QString state);
    void failure(QString message);
    void notice(QString message);
    void saved(QString path);
    void metrics(QVariantMap data);
    void method(QString method, QString encoder);
    void recording(bool active);
    void frames(QList<QImage> images, qint64 at);

  private:
    QString runtime_, config_, recordPath_, encoderName_, captureMethod_;
    Settings settings_;
    bool initialized_ = false, recording_ = false, stopping_ = false, saving_ = false, sourceWarned_ = false, gameFallback_ = false;
    int queuedSaves_ = 0, lightTicks_ = 0;
    float whiteNits_ = 0;
    std::atomic<quint64> replayGeneration_{0};
    QElapsedTimer elapsed_, saveElapsed_;
    QElapsedTimer replayUp_;          // restarted when the replay output starts: the capture warms up before it
    bool warmupPending_ = false;      // a save request is waiting for the capture to warm up
    QTimer *timer_ = nullptr;
    QTimer *watchdog_ = nullptr;
    FrameGrabber grabber_{[this](QList<QImage> images, qint64 at) { emit frames(images, at); }};
    obs_source_t *source_ = nullptr, *audio_ = nullptr, *mic_ = nullptr, *voice_ = nullptr;
    obs_scene_t *scene_ = nullptr;
    obs_encoder_t *video_ = nullptr, *aac_ = nullptr;
    // Optional extra MP4 tracks: game/system only, microphone only, voice chat only. Track 0 stays the full mix.
    obs_encoder_t *tracks_[3]{};
    bool createTracks();
    void releaseTracks();
    obs_output_t *replay_ = nullptr, *record_ = nullptr;
    bool createOutputs(const QString &);
    bool fallbackToSoftware();
    void releasePipeline();
    bool fallbackGameToWindow();
    void matchScreenLight();
    void requestSave();
    void handleSaved();
    void handleStopped(bool replay, int code);
    void error(const QString &);
    static void onSaved(void *, calldata_t *);
    static void onReplayStop(void *, calldata_t *);
    static void onRecordStop(void *, calldata_t *);
};
} // namespace cf
Q_DECLARE_METATYPE(cf::Settings)

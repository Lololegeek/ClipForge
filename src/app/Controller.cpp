#include "Controller.h"
#include "Overlay.h"
#include "integrations/DiscordPresence.h"
#include "platform/WindowCatalog.h"
#include "settings/Recommendation.h"
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMenu>
#include <QPainter>
#include <QProcess>
#include <QScreen>
#include <QStorageInfo>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QUrl>
#include <windows.h>
#include <powrprof.h>
namespace cf {
namespace {
// Called by Windows on its own thread when the PC suspends or resumes.
ULONG CALLBACK powerCallback(PVOID context, ULONG type, PVOID) {
    if (type == PBT_APMRESUMEAUTOMATIC || type == PBT_APMRESUMESUSPEND)
        QMetaObject::invokeMethod(static_cast<Controller *>(context), "resumedFromSleep", Qt::QueuedConnection);
    return 0;
}
} // namespace

Controller::Controller(QString runtime, QString data, QString tools, bool test)
    : data_(data), settings_(Settings::load(data + "/settings.json")), library_(data + "/library.sqlite"),
      previews_(tools, data + "/previews"),
      jobs_(tools, data + "/thumbnails"), slideshow_(tools), bestOf_(tools), subtitles_(tools, data + "/speech"), packer_(tools, data + "/packing"),
      updater_(data), engine_(new ObsEngine(runtime, data + "/obs")), test_(test) {
    qRegisterMetaType<Settings>();
    qRegisterMetaType<QList<QImage>>();
    qRegisterMetaType<QList<QRectF>>();
    if (test_) {
        settings_.clips = data_ + "/clips";
        settings_.width = 1280;
        settings_.height = 720;
        settings_.fps = 30;
        settings_.bitrate = 5000;
        settings_.replaySeconds = 15;
        settings_.microphone = "disabled";
        settings_.audio = "system";
    }
    connect(&slideshow_, &SlideshowExport::progress, this, [this](double v) {
        slideshowProgress_ = v;
        emit changed();
    });
    connect(&slideshow_, &SlideshowExport::finished, this, [this](QString dest, bool ok, QString error) {
        if (ok) {
            notify("Diaporama exporté : " + QFileInfo(dest).fileName() + " (cliquez pour l'ouvrir)");
            notifyClip_ = dest;
        } else {
            notify(error, error != "Export annulé.");
        }
        emit changed();
    });
    connectBestOf();
    connectSubtitles();
    engine_->moveToThread(&worker_);
    connect(&worker_, &QThread::started, engine_, &ObsEngine::initialize);
    connect(&worker_, &QThread::finished, engine_, &QObject::deleteLater);
    connect(engine_, &ObsEngine::ready, this, [this](QVariantList e, QVariantList s, QVariantList m) {
        ready_ = true;
        encoders_ = e;
        targets_ = s;
        microphones_ = m;
        if (settings_.target.isEmpty())
            for (auto entry : s) {
                auto t = entry.toMap();
                if (t["mode"] == "display") {
                    settings_.target = t["value"].toString();
                    break;
                }
            }
        emit changed();
        emit catalogChanged();
        emit configChanged();
        if (test_)
            runSelfTest();
        else if (settings_.alwaysReplay && !uiOnly_)
            start();
    });
    connect(engine_, &ObsEngine::state, this, [this](QString s) {
        // saved() always arrives before the state leaves "Saving". A save that ends without a file (30 s
        // timeout, failed request, software fallback, stop) sends none: drop its pending entry, or the next
        // clip would inherit its length, game and markers.
        if ((state_ == "Saving" && s != "Saving") || s == "Idle" || s == "Error")
            pendingClips_.clear();
        state_ = s;
        if (s == "Buffering" || s == "Recording")
            replayRetries_ = 0;
        if (s == "Buffering")
            // A fresh pipeline starts unmuted: push-to-talk keeps the microphone closed until the key is held.
            setMicMuted(settings_.pushToTalk || (micMuted_ && settings_.micKey));
        else if (s == "Error")
            scheduleReplayRetry();
        updateTrayState();
        emit changed();
        if (restartPending_ && (s == "Idle" || s == "Error")) {
            restartPending_ = false;
            QTimer::singleShot(150, this, &Controller::start);
        }
    });
    connect(engine_, &ObsEngine::method, this, [this](QString m, QString e) {
        method_ = m;
        encoder_ = e;
        emit changed();
    });
    connect(engine_, &ObsEngine::recording, this, [this](bool r) {
        recording_ = r;
        emit changed();
    });
    connect(engine_, &ObsEngine::metrics, this, [this](QVariantMap m) {
        for (auto it = m.begin(); it != m.end(); ++it)
            metrics_[it.key()] = it.value();
        QStorageInfo disk(settings_.clips);
        metrics_["diskGB"] = std::max(0.0, double(disk.bytesAvailable()) / 1073741824.0);
        if (!test_ && disk.isValid() && metrics_["diskGB"].toDouble() < 2.0 && (!diskGate_.isValid() || diskGate_.elapsed() > 600000)) {
            diskGate_.restart();
            notify("Espace disque faible (moins de 2 Go) : les prochains clips risquent d'échouer.", true);
            toast("Disque presque plein", "Libérez de l'espace pour continuer à clipper.", Overlay::Error);
        }
        if (test_)
            testSamples_.append(QJsonObject::fromVariantMap(metrics_));
        emit changed();
    });
    connect(engine_, &ObsEngine::failure, this, [this](QString s) {
        notify(s, true);
        toast("ClipForge", s, Overlay::Error);
    });
    connect(engine_, &ObsEngine::notice, this, [this](QString s) {
        notify(s);
        toast("ClipForge", s, Overlay::Info);
    });
    connect(&jobs_, &MediaJobs::failure, this, [this](QString s) { notify(s, true); });
    connect(&library_, &ClipModel::failure, this, [this](QString s) { notify(s, true); });
    connect(engine_, &ObsEngine::saved, this, &Controller::clipSaved);
    connect(&jobs_, &MediaJobs::trimmed, this, [this](QString p) {
        lastClip_ = p;
        const QString g = clipGames_.take(p);
        jobs_.import(p, g.isEmpty() ? game_ : g, true);
        emit changed();
    });
    connect(&jobs_, &MediaJobs::imported, this, &Controller::clipImported);
    connect(&jobs_, &MediaJobs::imported, this, &Controller::openWhenImported); // after the upsert
    connectPacker();
    connect(&jobs_, &MediaJobs::shrunk, this, [this](QString source, QString copy, bool ok) {
        if (ok)
            uploadToDiscord(copy, source, true, true);
        else {
            discordDurations_.remove(source);
            notify("Envoi Discord automatique : compression du clip impossible.", true);
        }
    });
    connect(&jobs_, &MediaJobs::snapshotReady, this, [this](QString p) {
        QApplication::clipboard()->setImage(QImage(p));
        notify("Image enregistrée et copiée : " + QFileInfo(p).fileName());
    });
    pttTimer_.setInterval(40);
    connect(&pttTimer_, &QTimer::timeout, this, [this] {
        // RegisterHotKey only reports the press; the release is polled while the key is held.
        if (!(GetAsyncKeyState(hotkey::vk(settings_.micKey)) & 0x8000)) {
            pttTimer_.stop();
            setMicMuted(true);
        }
    });
    connect(&jobs_, &MediaJobs::thumbnail, &library_, &ClipModel::setThumbnail);
    connect(&jobs_, &MediaJobs::exportProgress, this, [this](double p) {
        progress_ = p;
        emit changed();
    });
    connect(&jobs_, &MediaJobs::exportBusy, this, [this](bool busy) {
        if (!busy && sharing_) // exported() came first when it worked: this one failed or was cancelled
            finishShare({});
        emit changed();
    });
    connect(&jobs_, &MediaJobs::exported, this, [this](QString p) {
        lastExport_ = p;
        if (sharing_) {
            finishShare(p);
            return;
        }
        if (p.endsWith(".mp4", Qt::CaseInsensitive))
            jobs_.import(p, exportGame_);
        notify("Export terminé : " + QFileInfo(p).fileName());
    });
    const auto cli = QCoreApplication::arguments();
    uiOnly_ = cli.contains("--ui-test") || cli.contains("--editor-test") || cli.contains("--screenshot");
    if (!test_ && !uiOnly_) {
        connectTray();
        static HPOWERNOTIFY powerHandle = nullptr;
        if (!powerHandle) {
            DEVICE_NOTIFY_SUBSCRIBE_PARAMETERS params{powerCallback, this};
            RegisterSuspendResumeNotification(&params, DEVICE_NOTIFY_CALLBACK);
        }
        if (auto *screen = QGuiApplication::primaryScreen())
            connect(screen, &QScreen::geometryChanged, this, &Controller::displayChanged);
        overlay_ = new Overlay;
        connect(&hotkeys_, &GlobalHotkeys::save, this, &Controller::saveReplay);
        connect(&hotkeys_, &GlobalHotkeys::saveFull, this, &Controller::saveFull);
        connect(&hotkeys_, &GlobalHotkeys::marker, this, &Controller::addMarker);
        connect(&hotkeys_, &GlobalHotkeys::mic, this, &Controller::micKey);
        configureHotkeys();
        QTimer::singleShot(30000, this, [this] { cleanupLibrary(); });
        // Follows the installed copy when it moves; an instance with its own data folder must not take its place.
        if (autostart() && !QCoreApplication::arguments().contains("--data-dir"))
            setAutostart(true);
        connect(&updater_, &Updater::changed, this, &Controller::changed);
        connect(&updater_, &Updater::message, this, [this](const QString &text) { notify(text); });
        updateTimer_.setInterval(6 * 3600 * 1000);
        connect(&updateTimer_, &QTimer::timeout, this, [this] {
            if (settings_.autoUpdate)
                updater_.check(false, true);
        });
        updateTimer_.start();
        QTimer::singleShot(20000, this, [this] {
            if (settings_.autoUpdate)
                updater_.check(false, true);
        });
        detection_.setInterval(2500);
        connect(&detection_, &QTimer::timeout, this, &Controller::detect);
        startPresence();
        startKillWatch();
        detection_.start();
        // Watch folder: videos dropped into the clips folder by other tools appear without a restart.
        watchTimer_.setInterval(20000);
        connect(&watchTimer_, &QTimer::timeout, this, &Controller::scan);
        watchTimer_.start();
        QTimer::singleShot(0, this, &Controller::scan);
    }
    worker_.setObjectName("Capture OBS");
    worker_.start();
    if (!library_.isOpen())
        notify("Bibliothèque inaccessible : " + library_.error(), true);
}
Controller::~Controller() {
    QMetaObject::invokeMethod(engine_, &ObsEngine::shutdown, Qt::BlockingQueuedConnection);
    worker_.quit();
    worker_.wait();
    delete tray_;
    delete overlay_;
}
void Controller::connectTray() {
    tray_ = new QSystemTrayIcon(this);
    tray_->setIcon(QApplication::windowIcon());
    tray_->setToolTip(QString("ClipForge · %1 pour sauvegarder").arg(hotkey::name(settings_.saveKey)));
    auto menu = new QMenu;
    menu->addAction("Ouvrir ClipForge", this, &Controller::showWindow);
    menu->addAction("Sauvegarder le replay", this, &Controller::saveReplay);
    menu->addAction("Sauvegarder tout le tampon", this, &Controller::saveFull);
    menu->addAction("Activer la capture", this, &Controller::start);
    menu->addAction("Arrêter la capture", this, &Controller::stop);
    menu->addSeparator();
    menu->addAction("Quitter", this, &Controller::quit);
    tray_->setContextMenu(menu);
    connect(tray_, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::DoubleClick)
            emit showWindow();
    });
    connect(tray_, &QSystemTrayIcon::messageClicked, this, [this] {
        // Clicking the "Clip sauvegardé" notification plays the clip; other notices just open the window.
        if (!notifyClip_.isEmpty() && QFileInfo::exists(notifyClip_))
            QDesktopServices::openUrl(QUrl::fromLocalFile(notifyClip_));
        else
            emit showWindow();
    });
    connect(tray_, &QObject::destroyed, menu, &QObject::deleteLater);
    tray_->show();
    updateTrayState();
}
void Controller::scheduleReplayRetry() {
    // The replay must come back by itself after a transient failure (GPU reset, busy encoder), a few times at most.
    if (!settings_.alwaysReplay || test_ || uiOnly_ || quitting_ || replayRetries_ >= 3)
        return;
    int delay = 4000 * ++replayRetries_;
    QTimer::singleShot(delay, this, [this] {
        if (state_ == "Error" && !quitting_)
            start();
    });
}
void Controller::resumedFromSleep() {
    qInfo("Sortie de veille détectée");
    if (!settings_.alwaysReplay || test_ || uiOnly_ || quitting_ || state_ == "Initializing" || state_ == "Saving")
        return;
    // After sleep the graphics driver often invalidates the capture: restart it cleanly once the PC is awake.
    QTimer::singleShot(5000, this, [this] {
        if (quitting_)
            return;
        replayRetries_ = 0;
        if (state_ == "Idle" || state_ == "Error") {
            start();
            return;
        }
        if (state_ == "Buffering") {
            stop();
            QTimer::singleShot(3000, this, [this] {
                if (!quitting_ && (state_ == "Idle" || state_ == "Error"))
                    start();
            });
            notify("Retour de veille : l'Instant Replay a été relancé.");
        }
    });
}
void Controller::displayChanged() {
    if (!settings_.alwaysReplay || !settings_.native() || test_ || uiOnly_ || quitting_ || state_ != "Buffering")
        return;
    qInfo("Changement de résolution détecté");
    // Debounced: Windows fires several events during a mode switch.
    static QTimer *debounce = nullptr;
    if (!debounce) {
        debounce = new QTimer(this);
        debounce->setSingleShot(true);
        connect(debounce, &QTimer::timeout, this, [this] {
            if (state_ != "Buffering")
                return;
            stop();
            QTimer::singleShot(3000, this, [this] {
                if (!quitting_ && (state_ == "Idle" || state_ == "Error"))
                    start();
            });
            notify("Résolution modifiée : l'Instant Replay a été relancé.");
        });
    }
    debounce->start(2500);
}
bool Controller::gate(QElapsedTimer &t, int ms) {
    if (t.isValid() && t.elapsed() < ms)
        return false;
    t.restart();
    return true;
}
void Controller::toast(const QString &title, const QString &subtitle, int kind) {
    if (overlay_ && settings_.gameOverlay)
        overlay_->show(title, subtitle, Overlay::Kind(kind));
}
void Controller::notify(QString s, bool error, bool inApp) {
    message_ = s;
    // Identical notices (key mashing, repeated failures) are shown and logged once per few seconds.
    bool repeat = s == lastNotice_ && notifyGate_.isValid() && notifyGate_.elapsed() < 4000;
    lastNotice_ = s;
    notifyGate_.restart();
    if (repeat) {
        emit changed();
        return;
    }
    qInfo().noquote() << (error ? "ERROR: " : "INFO: ") + s;
    if (inApp)
        emit noticed(s, error);
    notifyClip_.clear();
    if (tray_)
        tray_->showMessage("ClipForge", s, error ? QSystemTrayIcon::Warning : QSystemTrayIcon::Information,
                           3500);
    emit changed();
}
} // namespace cf

namespace cf {
// Tray icon with a small status dot: green while the replay buffer runs, red while recording.
void Controller::updateTrayState() {
    if (!tray_)
        return;
    const bool buffering = state_ == "Buffering", rec = state_ == "Recording";
    QIcon icon = QApplication::windowIcon();
    if (buffering || rec) {
        QPixmap px = icon.pixmap(64, 64);
        if (!px.isNull()) {
            QPainter g(&px);
            g.setRenderHint(QPainter::Antialiasing);
            g.setPen(QPen(QColor(20, 21, 30), 4));
            g.setBrush(rec ? QColor("#ff5c6c") : QColor("#4ade80"));
            g.drawEllipse(QRectF(38, 38, 22, 22));
            g.end();
            icon = QIcon(px);
        }
    }
    tray_->setIcon(icon);
    const QString status = rec ? "enregistrement" : buffering ? "replay actif" : "replay arrêté";
    tray_->setToolTip(QString("ClipForge · %1 · %2 pour sauvegarder").arg(status, hotkey::name(settings_.saveKey)));
}
} // namespace cf

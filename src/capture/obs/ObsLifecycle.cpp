#include "platform/WindowCatalog.h"
#include "capture/ObsEngine.h"
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QStorageInfo>
#include <QThread>
#include <QUuid>
#include <algorithm>
#include <iterator>
#include <objbase.h>
#include <psapi.h>
#include <windows.h>
namespace cf {
void ObsEngine::stop() {
    if (!replay_) {
        emit state("Idle");
        return;
    }
    if (saving_) {
        emit failure("Attendez la fin des sauvegardes avant d'arrêter.");
        return;
    }
    emit state("Stopping");
    stopping_ = true;
    queuedSaves_ = 0;
    if (record_ && obs_output_active(record_))
        obs_output_stop(record_);
    if (replay_ && obs_output_active(replay_))
        obs_output_stop(replay_);
    QTimer::singleShot(250, this, [this] {
        if ((replay_ && obs_output_active(replay_)) || (record_ && obs_output_active(record_))) {
            QTimer::singleShot(250, this, &ObsEngine::stop);
            return;
        }
        releasePipeline();
        emit state("Idle");
    });
}
void ObsEngine::releasePipeline() {
    ++replayGeneration_;
    if (watchdog_)
        watchdog_->stop();
    saving_ = false;
    queuedSaves_ = 0;
    if (record_) {
        signal_handler_disconnect(obs_output_get_signal_handler(record_), "stop", onRecordStop, this);
        if (obs_output_active(record_))
            obs_output_force_stop(record_);
        obs_output_release(record_);
        record_ = nullptr;
    }
    if (replay_) {
        signal_handler_disconnect(obs_output_get_signal_handler(replay_), "saved", onSaved, this);
        signal_handler_disconnect(obs_output_get_signal_handler(replay_), "stop", onReplayStop, this);
        if (obs_output_active(replay_))
            obs_output_force_stop(replay_);
        obs_output_release(replay_);
        replay_ = nullptr;
    }
    if (video_) {
        obs_encoder_release(video_);
        video_ = nullptr;
    }
    if (aac_) {
        obs_encoder_release(aac_);
        aac_ = nullptr;
    }
    releaseTracks();
    for (int i = 0; i < 4; ++i)
        obs_set_output_source(i, nullptr);
    if (scene_) {
        obs_scene_release(scene_);
        scene_ = nullptr;
    }
    if (source_) {
        obs_source_release(source_);
        source_ = nullptr;
    }
    if (audio_) {
        obs_source_release(audio_);
        audio_ = nullptr;
    }
    if (mic_) {
        obs_source_release(mic_);
        mic_ = nullptr;
    }
    if (voice_) {
        obs_source_release(voice_);
        voice_ = nullptr;
    }
    recording_ = false;
    emit recording(false);
}
void ObsEngine::stats() {
    if (!initialized_)
        return;
    if (replay_ && ++lightTicks_ % 10 == 0)
        matchScreenLight();
    PROCESS_MEMORY_COUNTERS_EX pm{};
    pm.cb = sizeof(pm);
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&pm), sizeof(pm));
    QVariantMap m{
        {"fps", obs_get_active_fps()},
        {"lagged", qulonglong(obs_get_lagged_frames())},
        {"total", qulonglong(obs_get_total_frames())},
        {"frameMs", obs_get_average_frame_time_ns() / 1000000.0},
        {"ramMB", double(pm.WorkingSetSize) / 1048576.0},
        {"bufferSeconds", replay_ ? std::min(qint64(settings_.replaySeconds), elapsed_.elapsed() / 1000) : 0},
        {"sourceWidth", source_ ? obs_source_get_width(source_) : 0},
        {"sourceHeight", source_ ? obs_source_get_height(source_) : 0}};
    if (replay_) {
        // Encoder load: frames the encoder could not take in time, plus the compressed size held in memory.
        auto v = obs_get_video();
        const auto encoded = video_output_get_total_frames(v), skipped = video_output_get_skipped_frames(v);
        m["skipped"] = qulonglong(skipped);
        m["encoderLoad"] = encoded ? 100.0 * double(skipped) / double(encoded + skipped) : 0.0;
        int audioKbps = 192;
        for (auto t : tracks_)
            audioKbps += t ? 160 : 0;
        const double seconds = m["bufferSeconds"].toDouble();
        m["bufferMB"] = std::min(double(settings_.memoryMB), (settings_.bitrate + audioKbps) * seconds / 8.0 / 1024.0);
        m["audioTracks"] = 1 + int(std::count_if(std::begin(tracks_), std::end(tracks_), [](auto *t) { return t != nullptr; }));
    }
    FILETIME creation, exit, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &creation, &exit, &kernel, &user)) {
        ULARGE_INTEGER k{}, u{};
        k.LowPart = kernel.dwLowDateTime;
        k.HighPart = kernel.dwHighDateTime;
        u.LowPart = user.dwLowDateTime;
        u.HighPart = user.dwHighDateTime;
        static quint64 last = 0;
        static ULONGLONG clock = 0;
        auto now = GetTickCount64();
        auto ticks = k.QuadPart + u.QuadPart;
        SYSTEM_INFO sys;
        GetSystemInfo(&sys);
        if (clock)
            m["cpu"] = double(ticks - last) / double(now - clock) / 100.0 / sys.dwNumberOfProcessors;
        last = ticks;
        clock = now;
    }
    emit metrics(m);
    // A missing game/window never silently broadens capture to the desktop.
    if (source_ && obs_source_get_width(source_))
        sourceWarned_ = false;
    if (replay_ && elapsed_.elapsed() > 8000 && !gameFallback_ && source_ && !obs_source_get_width(source_) &&
        settings_.mode == "game" && !settings_.target.isEmpty()) {
        // Only once the game window really exists; before that, the hook may simply be waiting for the launch.
        bool running = false;
        const QString exe = settings_.target.section(':', 2);
        for (const auto &w : windows())
            if (w.toMap().value("selector").toString().section(':', 2) == exe) {
                running = true;
                break;
            }
        gameFallback_ = running;
        if (running && fallbackGameToWindow()) {
            emit notice("Le jeu n'a pas pu être capturé directement : capture de sa fenêtre à la place.");
            return;
        }
    }
    if (replay_ && elapsed_.elapsed() > 10000 && source_ && !obs_source_get_width(source_) &&
        !sourceWarned_) {
        sourceWarned_ = true;
        emit failure("La source n'envoie pas d'image. Vérifiez le jeu ou choisissez une fenêtre/écran.");
    }
}
void ObsEngine::grab(QList<QRectF> regions) {
    if (initialized_ && replay_ && source_ && !stopping_)
        grabber_.request(regions, QSize(int(obs_source_get_width(source_)), int(obs_source_get_height(source_))));
}
void ObsEngine::shutdown() {
    if (!initialized_)
        return;
    if (timer_)
        timer_->stop();
    stopping_ = true;
    releasePipeline();
    grabber_.release();
    obs_wait_for_destroy_queue();
    obs_shutdown();
    initialized_ = false;
}
} // namespace cf
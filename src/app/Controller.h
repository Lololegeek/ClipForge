#pragma once
#include "capture/ObsEngine.h"
#include "export/ClipPacker.h"
#include "export/MediaJobs.h"
#include "export/SlideshowExport.h"
#include "hotkeys/GlobalHotkeys.h"
#include "kills/KillBurst.h"
#include "kills/KillWatcher.h"
#include "Updater.h"
#include "library/ClipModel.h"
#include "library/ClipPreviews.h"
#include "platform/LaunchRequest.h"
#include "share/PhoneShare.h"
#include "speech/SubtitleMaker.h"
#include <QDir>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QCoreApplication>
#include <QObject>
#include <QSet>
#include <QThread>
#include <QTimer>
#include <QVariantMap>
#include <memory>
class QSystemTrayIcon;
namespace cf {
void installCrashHandler(const QString &data);
class Overlay;
class DiscordPresence;
class Controller : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QString captureMethod READ captureMethod NOTIFY changed)
    Q_PROPERTY(QString encoder READ encoder NOTIFY changed)
    Q_PROPERTY(QString currentGame READ currentGame NOTIFY changed)
    Q_PROPERTY(bool engineReady READ engineReady NOTIFY changed)
    Q_PROPERTY(bool quitting READ quitting NOTIFY changed)
    Q_PROPERTY(QVariantMap config READ config NOTIFY configChanged)
    Q_PROPERTY(QVariantMap metrics READ metrics NOTIFY changed)
    Q_PROPERTY(QVariantList encoders READ encoders NOTIFY catalogChanged)
    Q_PROPERTY(QVariantList targets READ targets NOTIFY catalogChanged)
    Q_PROPERTY(QVariantList microphones READ microphones NOTIFY catalogChanged)
    Q_PROPERTY(QVariantList games READ games NOTIFY catalogChanged)
    Q_PROPERTY(QVariantList gameList READ gameList NOTIFY catalogChanged)
    Q_PROPERTY(QVariantMap selected READ selected NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList segments READ segments NOTIFY editChanged)
    Q_PROPERTY(bool exportBusy READ exportBusy NOTIFY changed)
    Q_PROPERTY(double exportProgress READ exportProgress NOTIFY changed)
    Q_PROPERTY(bool slideshowBusy READ slideshowBusy NOTIFY changed)
    Q_PROPERTY(double slideshowProgress READ slideshowProgress NOTIFY changed)
    Q_PROPERTY(QString lastClip READ lastClip NOTIFY changed)
    Q_PROPERTY(QString lastExport READ lastExport NOTIFY changed)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(bool autostart READ autostart NOTIFY changed)
    Q_PROPERTY(QString updateState READ updateState NOTIFY changed)
    Q_PROPERTY(QString updateVersion READ updateVersion NOTIFY changed)
    Q_PROPERTY(double updateProgress READ updateProgress NOTIFY changed)
    Q_PROPERTY(QString updateNotes READ updateNotes NOTIFY changed)
    Q_PROPERTY(double updateSizeMB READ updateSizeMB NOTIFY changed)
    Q_PROPERTY(bool updateDelta READ updateDelta NOTIFY changed)
    Q_PROPERTY(bool updateSelf READ updateSelf CONSTANT)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY editChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY editChanged)
    Q_PROPERTY(bool micMuted READ micMuted NOTIFY changed)
    Q_PROPERTY(QVariantMap edit READ edit NOTIFY editChanged)
    Q_PROPERTY(QVariantList captions READ captions NOTIFY editChanged)
    Q_PROPERTY(bool bestOfBusy READ bestOfBusy NOTIFY bestOfChanged)
    Q_PROPERTY(double bestOfProgress READ bestOfProgress NOTIFY bestOfChanged)
    Q_PROPERTY(QObject *phone READ phone CONSTANT)
    Q_PROPERTY(QObject *subtitles READ subtitles CONSTANT)
    Q_PROPERTY(QObject *previews READ previews CONSTANT)
    Q_PROPERTY(QString killStatus READ killStatus NOTIFY killsChanged)
    Q_PROPERTY(QVariantList killGames READ killGames CONSTANT)
    Q_PROPERTY(bool animations READ animations CONSTANT)
  public:
    Controller(QString runtime, QString data, QString tools, bool test = false);
    ~Controller();
    QString state() const {
        return state_;
    }
    QString message() const {
        return message_;
    }
    QString captureMethod() const {
        return method_;
    }
    QString encoder() const {
        return encoder_;
    }
    QString currentGame() const {
        return game_;
    }
    bool engineReady() const {
        return ready_;
    }
    bool quitting() const {
        return quitting_;
    }
    // The Settings page always edits the global settings, even while a game profile drives the capture.
    QVariantMap config() const {
        return stored().json().toVariantMap();
    }
    QVariantMap metrics() const {
        return metrics_;
    }
    QVariantList encoders() const {
        return encoders_;
    }
    QVariantList targets() const {
        return targets_;
    }
    QVariantList microphones() const {
        return microphones_;
    }
    QVariantList games() const {
        return games_;
    }
    // Programs for the Games page: {title, executable, running, game, key}; games first, saved profiles included.
    QVariantList gameList() const {
        return gameList_;
    }
    static QString programTitle(const QString &exePath);
    static bool looksLikeGame(const QString &exePath, bool fullscreen);
    QVariantMap selected() const {
        return selected_;
    }
    QVariantList segments() const;
    bool exportBusy() const {
        return jobs_.busy();
    }
    double exportProgress() const {
        return progress_;
    }
    bool slideshowBusy() const {
        return slideshow_.busy();
    }
    double slideshowProgress() const {
        return slideshowProgress_;
    }
    QString lastClip() const {
        return lastClip_;
    }
    QString lastExport() const {
        return lastExport_;
    }
    // Label shown in the UI; the numeric applicationVersion stays for update comparisons.
    QString version() const {
#ifdef CF_VERSION_LABEL
        return QStringLiteral(CF_VERSION_LABEL);
#else
        return QCoreApplication::applicationVersion();
#endif
    }
    bool autostart() const;
    QString updateState() const {
        return updater_.state();
    }
    QString updateVersion() const {
        return updater_.version();
    }
    double updateProgress() const {
        return updater_.progress();
    }
    QString updateNotes() const {
        return updater_.notes();
    }
    double updateSizeMB() const {
        return updater_.downloadSize() / 1048576.0;
    }
    bool updateDelta() const {
        return updater_.delta();
    }
    bool updateSelf() const {
        return updater_.selfUpdatable();
    }
    bool canUndo() const {
        return !undo_.isEmpty();
    }
    bool canRedo() const {
        return !redo_.isEmpty();
    }
    bool micMuted() const {
        return micMuted_;
    }
    bool bestOfBusy() const {
        return bestOf_.busy();
    }
    double bestOfProgress() const {
        return bestOfProgress_;
    }
    QObject *phone() {
        return &phone_;
    }
    QObject *subtitles() {
        return &subtitles_;
    }
    // Texts of the montage: {text, from, to, y, size, style, spoken}, see Caption.
    QVariantList captions() const;
    // Editor state that is not a segment: audio track count, the crop rectangle (0..1), and why the montage
    // cannot be exported without loss ("" = it can).
    QVariantMap edit() const;
    ClipModel *library() {
        return &library_;
    }
    QObject *previews() {
        return &previews_;
    }
    // Kill detection (KillActions.cpp): the game being followed, and every supported game.
    QString killStatus() const {
        return kills_ ? kills_->status() : QString();
    }
    QVariantList killGames() const {
        return KillWatcher::games();
    }
    // Windows > Accessibility > Visual effects > Animation effects.
    static bool animations();
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void saveReplay();
    Q_INVOKABLE void saveFull();
    Q_INVOKABLE void addMarker();
    Q_INVOKABLE void saveSeconds(double seconds); // the last `seconds` of the replay
    void toggleRecording(); // self-test only
    Q_INVOKABLE bool apply(QVariantMap settings);
    // Changes only the given settings, without a notification. App-level ones never wait for the capture.
    Q_INVOKABLE bool update(QVariantMap changes);
    // Capture values suited to this PC: {preset (0 Léger, 1 Équilibré, 2 Maximum), reason, settings}. Saves nothing.
    Q_INVOKABLE QVariantMap recommendedConfig() const;
    // Saves and applies the recommended capture values; folders, hotkeys and audio choices are kept.
    Q_INVOKABLE bool applyRecommended();
    // Shortcut helpers for the QML key editor: a code is (modifiers << 16) | virtual-key.
    Q_INVOKABLE QString keyName(int code) const {
        return hotkey::name(code);
    }
    // Builds a code from a QML key event (native virtual key + Qt modifiers); 0 if it is not a usable shortcut.
    Q_INVOKABLE int keyCode(int qtKey, int nativeScanCode, int qtModifiers) const {
        const int nativeVirtualKey = hotkey::fromQt(qtKey, nativeScanCode);
        if (!nativeVirtualKey)
            return 0;
        int m = 0;
        if (qtModifiers & Qt::ControlModifier)
            m |= hotkey::kCtrl;
        if (qtModifiers & Qt::AltModifier)
            m |= hotkey::kAlt;
        if (qtModifiers & Qt::ShiftModifier)
            m |= hotkey::kShift;
        const int code = hotkey::make(nativeVirtualKey, m);
        return hotkey::valid(code) ? code : 0;
    }
    Q_INVOKABLE bool keyUsable(int code, bool allowShift) const {
        return hotkey::valid(code) && (allowShift || !(hotkey::mods(code) & hotkey::kShift));
    }
    Q_INVOKABLE void selectClip(int index);
    Q_INVOKABLE void importVideos();
    Q_INVOKABLE void importFiles(QStringList urls);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void reveal(QString path);
    Q_INVOKABLE void copyPath(QString path);
    Q_INVOKABLE void copyFile(QString path);
    Q_INVOKABLE void sendToDiscord(QString path);
    // File the players can open: a .cfclip's video is copied once to a cache .mkv; other clips are unchanged.
    Q_INVOKABLE QString playable(QString path);
    // Shareable H.264 MP4 next to the clip (for .cfclip files), made in the background.
    Q_INVOKABLE void exportMp4(QString path);
    // Slideshow recap: image is the QImage of an ItemGrabResult. Files go to <clips>/Récaps.
    Q_INVOKABLE void saveRecapImage(QVariant image);
    Q_INVOKABLE void exportSlideshow(QVariantList clips, QVariant recapImage);
    Q_INVOKABLE void cancelSlideshowExport() {
        slideshow_.cancel();
    }
    Q_INVOKABLE void addSegment(double in, double out, double speed);
    Q_INVOKABLE void useSegment(double in, double out, double speed);
    Q_INVOKABLE void removeSegment(int index);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    // options: format, height, fps, codec, crf, maxMB, vertical, volume, gameVolume, micVolume.
    Q_INVOKABLE void exportClip(QVariantMap options);
    Q_INVOKABLE void cancelExport() {
        jobs_.cancelExport();
    }
    Q_INVOKABLE void setCrop(double x, double y, double w, double h);
    // ----- New interface (NextUiActions.cpp, ShareActions.cpp) -----
    // Opens a clip by library id; the current montage is kept when it is already the open one.
    Q_INVOKABLE void openClipId(int id);
    // Renames the open clip and its file; the players must have released the file.
    Q_INVOKABLE bool renameSelected(QString name);
    // Replaces every passage in one undo step: list of {in, out, speed, zoom, zoomX, zoomY} in export order.
    Q_INVOKABLE bool setSegments(QVariantList segments);
    // Exports the montage to <clips>/Exports without asking for a name. then: "" (file), "copy", "discord" or "phone".
    // Ends with shareFinished().
    Q_INVOKABLE void shareClip(QVariantMap options, QString then);
    // Puts a file any app can read on the clipboard: a .cfclip is converted to MP4 in <clips>/Exports first.
    Q_INVOKABLE void copyShareable(QString path);
    Q_INVOKABLE void captureFrame(double seconds);
    // ----- Montage effects (MontageActions.cpp) -----
    // Slow motion and zoom around a moment of the source; called again, takes them away.
    Q_INVOKABLE bool toggleKillFocus(double at);
    Q_INVOKABLE bool killFocused(double at) const;
    // undoable: false while a slider moves, after a first undoable change.
    Q_INVOKABLE bool setCaptions(QVariantList captions, bool undoable = true);
    // Writes what is said in the clip (SpeechActions.cpp); `subtitles` tells the progress.
    Q_INVOKABLE void makeSubtitles();
    // ----- Sharing (BestOfActions.cpp, PhoneActions.cpp) -----
    // Puts the best kills of these clips in one video of <clips>/Exports. Ends with bestOfFinished().
    Q_INVOKABLE bool makeBestOf(QVariantList clipIds);
    Q_INVOKABLE void cancelBestOf() {
        bestOf_.cancel();
    }
    // Offers a video on the local network; phoneReady() says when the QR code can be shown.
    Q_INVOKABLE void sendToPhone(QString path);
    Q_INVOKABLE void cleanupNow();
    Q_INVOKABLE void saveProject();
    Q_INVOKABLE void loadProject();
    Q_INVOKABLE void saveProfile(QString executable, QString name, QVariantMap overrides = {});
    Q_INVOKABLE void removeProfile(QString executable);
    Q_INVOKABLE void refreshWindows();
    Q_INVOKABLE void configurationFile(bool importing);
    Q_INVOKABLE void chooseClipsFolder();
    Q_INVOKABLE void createDiagnosticReport();
    Q_INVOKABLE void quit();
    Q_INVOKABLE void setAutostart(bool enabled);
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void installUpdate();
    void runSelfTest();
    // A request from Windows Explorer (double-click or right-click on a clip), at launch or forwarded by a
    // second ClipForge.exe: open the clip in the editor, or export it to MP4 next to it.
    void handleLaunch(const LaunchRequest &request);
    bool allowClose() const;
    // inApp: also announced by the toasts of the new interface (false when it shows something better).
    void notify(QString text, bool error = false, bool inApp = true);
  signals:
    void noticed(QString text, bool error);
    void clipReady(int id);                        // a clip just saved is in the library
    void shareFinished(QString path, QString then); // empty path: failed or cancelled
    void changed();
    void configChanged();
    void catalogChanged();
    void selectionChanged();
    void editChanged();
    void showWindow();
    void openEditor();
    void killsChanged();
    void bestOfChanged();
    void bestOfFinished(QString path, QString error); // both empty: cancelled
    void phoneReady();

  private:
    QString data_, state_ = "Initializing", message_, method_ = "—", encoder_ = "—", game_, lastClip_, lastExport_, exportGame_;
    Settings settings_; // what the capture runs with (global settings, or a game profile on top of them)
    Settings global_;   // the user's own settings while a profile is active
    QString profileExe_; // executable whose profile is applied; empty = none
    const Settings &stored() const {
        return profileExe_.isEmpty() ? settings_ : global_;
    }
    Settings &stored() {
        return profileExe_.isEmpty() ? settings_ : global_;
    }
    void useSettings(const Settings &next, const QString &why);
    static Settings withProfile(const Settings &base, const QJsonObject &profile);
    ClipModel library_;
    ClipPreviews previews_;
    MediaJobs jobs_;
    SlideshowExport slideshow_, bestOf_;
    PhoneShare phone_;
    SubtitleMaker subtitles_;
    QString subtitlesClip_; // the clip being listened to
    QString clipKey() const;
    void connectSubtitles();
    void addSubtitles(const QVector<SpokenWord> &words);
    double bestOfProgress_ = 0;
    QString bestOfGame_;
    // Play session being followed, for its automatic best-of: starts with the first kill.
    QString sessionProgram_, sessionGame_;
    qint64 sessionStart_ = 0;
    int closedChecks_ = 0;
    void connectBestOf();
    void watchSessionEnd();
    void finishSession(qint64 since, const QString &game);
    void offerToPhone(const QString &file, const QString &name);
    ClipPacker packer_;            // new replays -> .cfclip (ClipArchiveActions.cpp)
    QSet<QString> packQueue_;      // saved replays to turn into .cfclip once imported
    QSet<QString> pendingRemoval_; // packed originals that Windows did not let us delete yet
    void connectPacker();
    void packWhenReady(const QString &path, const QString &game, int attempt = 0);
    void clipPacked(const QString &source, const QString &archive, qint64 before, qint64 after,
                    const QString &note);
    void removeOriginal(const QString &path, int attempt);
    double slideshowProgress_ = 0;
    // One export at a time: a share ends with shareFinished(), a normal export joins the library.
    bool sharing_ = false;
    QString shareThen_;
    QSet<QString> copyWhenExported_, phoneWhenExported_; // .cfclip clips whose MP4 copy goes on the clipboard, to the phone
    void startExport(const QVariantMap &options, const QString &destination);
    void finishShare(const QString &path);
    QString exportsFolder() const;
    static QString freeName(const QDir &dir, const QString &base, const QString &ext);
    bool save(const Settings &next, bool quiet);
    QString recapFolder();
    GlobalHotkeys hotkeys_;
    Updater updater_;
    ObsEngine *engine_;
    QThread worker_;
    QSystemTrayIcon *tray_ = nullptr;
    QTimer detection_, updateTimer_, watchTimer_;
    int quitAttempts_ = 0;
    Overlay *overlay_ = nullptr;
    QElapsedTimer saveGate_, recordGate_, notifyGate_, diskGate_;
    QString lastNotice_;
    bool gate(QElapsedTimer &t, int ms);
    void toast(const QString &title, const QString &subtitle, int kind);
    bool ready_ = false, recording_ = false, test_ = false, quitting_ = false, autoStarted_ = false, uiOnly_ = false, restartPending_ = false;
    int replayRetries_ = 0;
    QString notifyClip_; // the clip a click on the Windows notification opens
    QVariantMap metrics_, selected_;
    QVariantList encoders_, targets_, microphones_, games_, gameList_;
    EditProject project_;
    QVector<EditProject> undo_, redo_;
    double progress_ = 0;
    QJsonArray testSamples_;
    void checkpoint();
    void detect();
    void scan();
    void updateTrayState();
    void connectTray();
    void scheduleReplayRetry();
    Q_INVOKABLE void resumedFromSleep();
    void displayChanged();
    // A clip request waits for OBS to write the file: how much of it to keep and when the key was pressed.
    struct PendingClip {
        double keep;
        qint64 at;
        QString game;
    };
    QList<PendingClip> pendingClips_;
    QVector<qint64> markers_;                   // epoch ms of markers still inside the buffer
    QHash<QString, QString> clipGames_;         // saved path -> game name, for clips still being trimmed
    QSet<QString> discordQueue_;                // new clips to send to Discord once imported
    QHash<QString, double> discordDurations_;   // clip -> duration, while an automatic Discord send is running
    struct Moments { // seconds before the end of the clip
        QVariantList markers, kills;
    };
    QHash<QString, Moments> clipMoments_; // saved path -> moments of clips not in the library yet
    KillWatcher *kills_ = nullptr;
    QVector<qint64> killTimes_; // epoch ms of kills still inside the buffer
    KillBurst burst_;           // kills waiting for their automatic clip
    qint64 lastClipAt_ = 0; // when the last clip was asked for
    QString killClipGame() const;
    QString killProgram_, killTitle_; // last supported game seen in front, and its name for the clips
    QTimer burstTimer_;
    void startKillWatch();
    void configureKills();
    void killSeen(qint64 at);
    void clipBurst();
    bool micMuted_ = false;
    QTimer pttTimer_;
    // title: what the overlay says instead of "Clip en cours…".
    void requestClip(double seconds, const QString &title = {}, const QString &game = {});
    void clipSaved(QString path);
    QString organizeClipFile(const QString &path, const QString &gameName);
    QString currentGameName() const;
    void clipImported(QVariantMap data);
    void openClip(const QVariantMap &clip); // in the editor (selectClip with a row instead of an index)
    QString pendingOpen_; // a clip opened from Explorer that is not in the library yet: open it once imported
    void openWhenImported(const QVariantMap &data);
    void autoDiscord(const QVariantMap &clip);
    void shrinkForDiscord(const QString &clip, double maxMB);
    // automatic: sent right after saving (quiet start, clickable result); removeAfter: file is a temporary copy.
    void uploadToDiscord(QString file, QString clip, bool automatic, bool removeAfter);
    void setMicMuted(bool muted);
    void micKey();
    void configureHotkeys();
    int cleanupLibrary();
    // Discord rich presence (Presence.cpp): the game being played, refreshed on the detection timer.
    std::unique_ptr<DiscordPresence> presence_;
    QString presenceExe_;                   // last game seen in the foreground, kept while it runs
    QHash<QString, QString> presenceTitles_; // lower-case exe -> game title, "" when it is not a game
    void startPresence();
    void updatePresence();
    QString presenceGame();
};
} // namespace cf

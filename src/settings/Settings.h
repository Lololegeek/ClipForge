#pragma once
#include <QJsonObject>
#include <QString>
#include <QStringList>
namespace cf {
struct Settings {
    QString clips, temporary, mode = "display", target, codec = "h264", encoder = "auto", audio = "system",
                              microphone = "disabled";
    int width = 1920, height = 1080, fps = 60, replaySeconds = 60, bitrate = 16000, memoryMB = 512;
    // Window selector of the application whose sound is recorded when audio == "process". Empty = the captured window.
    QString audioTarget;
    int saveKey = 0x77;
    // Optional F-keys (0 = off). Shift+saveKey always keeps the whole buffer; saveKey keeps clipSeconds (0 = all).
    int markerKey = 0, micKey = 0, clipSeconds = 0;
    // Library cleanup limits (0 = off). Favourites are never removed.
    int cleanupGB = 0, cleanupDays = 0;
    double systemVolume = 1.0, micVolume = 1.0;
    bool closeToTray = true, autoCapture = false, startMinimized = false, gameOverlay = true, captureCursor = true, autoUpdate = true, alwaysReplay = true, onboarded = false;
    bool voiceTrack = false; // the voice chat (Discord…) on a track of its own, apart from the game
    bool separateTracks = true, pushToTalk = false, saveSound = true;
    QString fileTemplate; // empty = keep OBS's own name; placeholders {jeu} {date} {heure}
    QString discordWebhook;
    bool discordAuto = false; // send every new clip to the webhook
    bool discordPresence = true; // "Clippe <jeu> avec ClipForge" on the Discord profile
    bool gameFolders = false;
    // New clips are stored as .cfclip; with high compression their video is re-encoded to AV1 in the
    // background (much smaller), otherwise it is kept as recorded.
    bool highCompression = false;
    // Kill detection: moments shown on the clips, and clips taken by themselves.
    bool killDetection = true, killAutoClip = false;
    bool bestOfAuto = false; // prepare the best-of of a session when its game is closed
    QString playerNames; // names of the user in their games, separated by commas
    int killMinimum = 1, killBefore = 10, killAfter = 6; // kills for a clip, seconds kept around them
    bool newUi = false;      // optional new interface; the classic one stays the default
    bool newUiIntro = false; // its presentation has been shown
    QJsonObject profiles;
    static Settings defaults();
    static Settings fromJson(const QJsonObject &o);
    QJsonObject json() const;
    QString validate() const;
    // Seconds really kept in memory: automatic clips need room for a few kills in a row, even with a short replay.
    int bufferSeconds() const;
    // 0×0 means "follow the screen resolution"; Controller::start resolves it to real pixels.
    bool native() const { return width == 0 && height == 0; }
    void repair(); // resets only the invalid fields to their defaults
    // Fields that are about the app, not the capture: a game profile never overrides them.
    // Application sound is asked for but no application can provide it (a screen has no app; a game needs a target).
    bool appAudioMissing() const;
    static const QStringList &appKeys();
    static Settings load(const QString &path);
    bool save(const QString &path, QString *error = nullptr) const;
};
} // namespace cf

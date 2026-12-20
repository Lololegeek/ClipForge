#include "editor/EditProject.h"
#include "export/MediaJobs.h"
#include "hotkeys/GlobalHotkeys.h"
#include "integrations/DiscordIpc.h"
#include "library/ClipModel.h"
#include "archive/ClipArchive.h"
#include "platform/FileAssociation.h"
#include "platform/LaunchRequest.h"
#include "settings/Recommendation.h"
#include "settings/Settings.h"
#include "export/SlideshowExport.h"
#include "SyntheticMedia.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>
#include <windows.h>
class CoreTests : public QObject {
    Q_OBJECT
  private slots:
    void slideshowStopsWhenToolsAreMissing() {
        // No ffprobe/ffmpeg anywhere: the export must end with an error, not stay busy forever.
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString clip = dir.filePath("clip.mp4");
        QFile f(clip);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("x");
        f.close();
        const QByteArray path = qgetenv("PATH");
        qputenv("PATH", "");
        cf::SlideshowExport slideshow(dir.filePath("missing-tools"));
        QSignalSpy finished(&slideshow, &cf::SlideshowExport::finished);
        QVariantMap m{{"path", clip}, {"duration", 2.0}, {"game", "Test"}};
        const bool started = slideshow.start({m}, QImage(), dir.filePath("out.mp4"));
        qputenv("PATH", path);
        QVERIFY(started);
        QVERIFY(finished.wait(5000));
        QCOMPARE(finished.first().at(1).toBool(), false);
        QVERIFY(!slideshow.busy());
    }
    void explorerLaunchRequests() {
        using R = cf::LaunchRequest;
        const QString clip = QFileInfo("C:/Clips/Replay 21-03.cfclip").absoluteFilePath();
        QCOMPARE(cf::parseLaunch({"ClipForge.exe"}).action, R::None);
        QCOMPARE(cf::parseLaunch({"ClipForge.exe", "--headless"}).action, R::None);
        QCOMPARE(cf::parseLaunch({"ClipForge.exe", "C:\\Clips\\Replay 21-03.cfclip"}), (R{R::Open, clip}));
        QCOMPARE(cf::parseLaunch({"ClipForge.exe", "--export-mp4", "C:\\Clips\\Replay 21-03.cfclip"}),
                 (R{R::ExportMp4, clip}));
        // Flag values are never taken for a clip.
        QCOMPARE(cf::parseLaunch({"ClipForge.exe", "--data-dir", "D:\\data", "--obs-runtime", "D:\\obs"}).action,
                 R::None);
        QCOMPARE(cf::parseLaunch({"ClipForge.exe", "--data-dir", "D:\\data", "C:/Clips/Replay 21-03.cfclip"}),
                 (R{R::Open, clip}));
        QCOMPARE(cf::parseLaunch({"ClipForge.exe", "--export-mp4"}).action, R::None);
        // The socket line survives accents and spaces, and a bare "show" from ClipForge 1.2 still works.
        for (const R &r : {R{R::Open, "C:/Clips/Défaite épique.cfclip"}, R{R::ExportMp4, "D:/A B/c.cfclip"}}) {
            const QByteArray line = cf::encodeLaunch(r);
            QVERIFY(line.endsWith('\n'));
            QCOMPARE(cf::decodeLaunch(line), r);
        }
        QCOMPARE(cf::decodeLaunch("show").action, R::Show);
        QCOMPARE(cf::decodeLaunch(cf::encodeLaunch({})).action, R::Show);
        QCOMPARE(cf::decodeLaunch("open\t").action, R::Show);
        QCOMPARE(cf::decodeLaunch("rm -rf\tC:/x").action, R::Show);
    }
    void savedClipIsAnnouncedAsCfclip() {
        // The toast names the file the clip ends up in, not the MP4 OBS writes first.
        QCOMPARE(QFileInfo(cf::archive::archivePathFor("C:/Clips/Valorant/Replay 21-03.mp4")).fileName(),
                 QString("Replay 21-03.cfclip"));
        QCOMPARE(QFileInfo(cf::archive::archivePathFor("C:/Clips/a.b.mp4")).fileName(), QString("a.b.cfclip"));
        QCOMPARE(QFileInfo(cf::archive::archivePathFor("C:/Clips/a.mp4")).absolutePath(), QString("C:/Clips"));
    }
    void libraryFindsAClipByItsWindowsPath() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        const QString clip = d.filePath("Replay.cfclip");
        cf::ClipModel model(d.filePath("library.sqlite"));
        QVERIFY(model.isOpen());
        model.upsert({{"path", clip}, {"name", "Replay"}, {"duration", 12.0}, {"size", 5}, {"created", "2026-12-20"},
                      {"game", "Valorant"}});
        // Explorer passes backslashes and may change the case; the search filter must not hide the clip.
        model.filter("nothing matches this");
        QCOMPARE(model.count(), 0);
        const auto row = model.byPath(QDir::toNativeSeparators(clip).toUpper());
        QCOMPARE(row["path"].toString(), clip);
        QCOMPARE(row["game"].toString(), QString("Valorant"));
        QVERIFY(row.contains("id"));
        QVERIFY(model.byPath(d.filePath("other.cfclip")).isEmpty());
    }
    void cfclipAssociation() {
        // A test key under HKEY_CURRENT_USER, never the real Software\\Classes.
        const QString root = "Software\\ClipForgeTests\\Classes";
        const QString exe = "C:/Users/Test/AppData/Local/Programs/ClipForge/ClipForge.exe";
        RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\ClipForgeTests");
        QVERIFY(!cf::association::isRegistered(exe, root));
        QVERIFY(cf::association::registerCfclip(exe, root));
        QVERIFY(cf::association::isRegistered(exe, root));
        QVERIFY(!cf::association::isRegistered("D:/ClipForge/ClipForge.exe", root));
        QCOMPARE(cf::association::openCommand(exe),
                 QString("\"C:\\Users\\Test\\AppData\\Local\\Programs\\ClipForge\\ClipForge.exe\" \"%1\""));
        QCOMPARE(cf::association::exportCommand(exe),
                 QString("\"C:\\Users\\Test\\AppData\\Local\\Programs\\ClipForge\\ClipForge.exe\" "
                         "--export-mp4 \"%1\""));
        // Moving ClipForge (a new install folder) rewrites the commands.
        QVERIFY(cf::association::registerCfclip("D:/ClipForge/ClipForge.exe", root));
        QVERIFY(cf::association::isRegistered("D:/ClipForge/ClipForge.exe", root));
        QCOMPARE(RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\ClipForgeTests"), LSTATUS(ERROR_SUCCESS));
    }
    void discordPresence() {
        namespace d = cf::discord;
        QCOMPARE(d::details("Valorant"), QString("Clippe Valorant avec ClipForge"));
        QCOMPARE(d::details("  "), QString("Clippe avec ClipForge"));
        QVERIFY(d::details(QString(300, 'x')).size() <= 128);
        const auto a = d::activity("Valorant", 1700000000);
        QCOMPARE(a["timestamps"].toObject()["start"].toInteger(), 1700000000);
        const auto button = a["buttons"].toArray().first().toObject();
        QCOMPARE(button["url"].toString(), QString(d::kDownloadUrl));
        QVERIFY(button["label"].toString().size() <= 32);
        QVERIFY(!d::setActivity(1, {}, "1")["args"].toObject().contains("activity"));
        // Two frames and half of a third: the half stays in the buffer.
        QByteArray buffer = d::encode(d::Frame, {{"evt", "READY"}}) + d::encode(d::Ping, {{"n", 1}});
        const QByteArray third = d::encode(d::Close, {{"code", 4000}});
        buffer += third.left(5);
        auto messages = d::decode(buffer);
        QCOMPARE(messages.size(), 2);
        QCOMPARE(messages[0].body["evt"].toString(), QString("READY"));
        QCOMPARE(messages[1].op, quint32(d::Ping));
        QCOMPARE(buffer.size(), 5);
        buffer += third.mid(5);
        messages = d::decode(buffer);
        QCOMPARE(messages.size(), 1);
        QCOMPARE(messages[0].body["code"].toInt(), 4000);
        QVERIFY(buffer.isEmpty());
        QVERIFY(cf::Settings::defaults().discordPresence);
        QVERIFY(cf::Settings::appKeys().contains("discordPresence"));
    }
    void settingsValidation() {
        auto s = cf::Settings::defaults();
        QVERIFY(s.validate().isEmpty());
        s.width = 1919;
        QVERIFY(!s.validate().isEmpty());
        s.width = 1920;
        s.fps = 59;
        QVERIFY(!s.validate().isEmpty());
        s.fps = 60;
        s.saveKey = 0x10;
        QVERIFY(!s.validate().isEmpty());
    }
    void atomicSettings() {
        QTemporaryDir d;
        auto s = cf::Settings::defaults();
        s.clips = d.path();
        s.replaySeconds = 600;
        QString p = d.filePath("settings.json");
        QVERIFY(s.save(p));
        QCOMPARE(cf::Settings::load(p).replaySeconds, 600);
        s.width = 1;
        QVERIFY(!s.save(p));
        QCOMPARE(cf::Settings::load(p).width, 1920);
    }
    void hotkeyCodes() {
        using namespace cf::hotkey;
        QVERIFY(valid(0x77));                                // plain F8 (old settings files)
        QVERIFY(!valid(0x41));                               // bare "A" would hijack typing
        QVERIFY(valid(make('K', kCtrl | kAlt)));
        QVERIFY(!valid(make(0x10, kCtrl)));                  // a modifier alone is not a shortcut
        QCOMPARE(name(0), QString("Désactivée"));
        QCOMPARE(name(0x77), QString("F8"));
        QCOMPARE(name(make('K', kCtrl | kShift)), QString("Ctrl+Maj+K"));
        cf::Settings s = cf::Settings::defaults();
        s.saveKey = make(0x77, kShift);
        QVERIFY(!s.validate().isEmpty());                    // Shift+save is the whole-buffer key
        s.saveKey = make('G', kCtrl);
        s.markerKey = make('G', kCtrl | kShift);
        QVERIFY(!s.validate().isEmpty());
        s.markerKey = make('H', kCtrl);
        QVERIFY(s.validate().isEmpty());
    }
    void appOnlyAudio() {
        auto s = cf::Settings::defaults();
        s.audio = "process";
        s.mode = "display";
        s.target = "\\\\?\\DISPLAY1";
        QVERIFY(!s.validate().isEmpty());               // a screen has no application to record
        s.audioTarget = "Discord:Chrome_WidgetWin_1:Discord.exe";
        QVERIFY(s.validate().isEmpty());                // Discord's sound while the screen is captured
        QCOMPARE(cf::Settings::fromJson(s.json()).audioTarget, s.audioTarget);
        s.mode = "window";
        s.target = "Jeu:UnityWndClass:Game.exe";
        s.audioTarget.clear();
        QVERIFY(s.validate().isEmpty());                // no choice made: the captured window is the application
        auto legacy = cf::Settings::defaults();         // an older file that asked for an app but chose none
        legacy.audio = "process";
        legacy.mode = "display";
        legacy.target = "\\\\?\\DISPLAY1";
        legacy.replaySeconds = 120;
        legacy.repair();
        QCOMPARE(legacy.audio, QString("system"));      // only that field falls back
        QCOMPARE(legacy.replaySeconds, 120);
    }
    void recommendedConfig() {
        using namespace cf;
        const Settings base = Settings::defaults();
        Hardware weak;                                      // no graphics encoder: software x264 at 720p30
        auto r = recommend(base, weak);
        QCOMPARE(r.preset, 0);
        QCOMPARE(r.settings.encoder, QString("obs_x264"));
        QCOMPARE(r.settings.width, 1280);
        QCOMPARE(r.settings.fps, 30);
        QVERIFY(!r.hardwareEncoder);

        Hardware amd;                                       // AMD card on a 1080p screen: balanced preset
        amd.encoderIds = {"h264_texture_amf", "h265_texture_amf"};
        r = recommend(base, amd);
        QCOMPARE(r.preset, 1);
        QCOMPARE(r.settings.width, 1920);
        QCOMPARE(r.settings.bitrate, 16000);
        QCOMPARE(r.settings.encoder, QString("auto"));
        QVERIFY(r.settings.validate().isEmpty());

        Hardware strong = amd;                              // 1440p screen, 12 threads, 32 GB: maximum
        strong.screenHeight = 1440;
        strong.threads = 12;
        strong.ramMB = 32768;
        r = recommend(base, strong);
        QCOMPARE(r.preset, 2);
        QCOMPARE(r.settings.height, 1440);
        QVERIFY(r.settings.validate().isEmpty());

        Settings mine = base;                               // the user's own choices survive the recommendation
        mine.clips = base.clips;
        mine.saveKey = Settings::defaults().saveKey;
        mine.replaySeconds = 120;
        r = recommend(mine, strong);
        QCOMPARE(r.settings.clips, base.clips);
        QCOMPARE(r.settings.replaySeconds, 120);
        QVERIFY(r.settings.memoryMB >= 256 && r.settings.memoryMB <= 2048);

        QVERIFY(hasHardwareEncoder({"obs_nvenc_h264_tex"}));
        QVERIFY(hasHardwareEncoder({"obs_qsv11_v2"}));
        QVERIFY(!hasHardwareEncoder({"obs_x264"}));
    }
    void nativeResolution() {
        cf::Settings s = cf::Settings::defaults();
        s.width = 0;
        s.height = 0;
        QVERIFY(s.native());
        QVERIFY(s.validate().isEmpty());
        s.width = 1920; // half-native is not a thing
        QVERIFY(!s.validate().isEmpty());
        s.height = 1080;
        s.width = 0;
        s.repair();
        QVERIFY(!s.native()); // repair resets the inconsistent pair to the defaults
    }
    void wrongTypesKeepDefaults() {
        auto s = cf::Settings::fromJson(QJsonDocument::fromJson(
            R"({"systemVolume":"loud","micVolume":null,"fps":"x","replaySeconds":[1],"gameFolders":"yes"})").object());
        const auto d = cf::Settings::defaults();
        QCOMPARE(s.systemVolume, d.systemVolume);
        QCOMPARE(s.micVolume, d.micVolume);
        QCOMPARE(s.fps, d.fps);
        QCOMPARE(s.replaySeconds, d.replaySeconds);
        QCOMPARE(s.gameFolders, d.gameFolders);
    }
    void qtKeyMapping() {
        QCOMPARE(cf::hotkey::fromQt(Qt::Key_F9, 0), 0x78);
        QCOMPARE(cf::hotkey::fromQt(Qt::Key_X, 0), int('X'));
        QCOMPARE(cf::hotkey::fromQt(Qt::Key_Control, 0), 0);
        QVERIFY(cf::hotkey::valid(cf::hotkey::make(cf::hotkey::fromQt(Qt::Key_X, 0), cf::hotkey::kCtrl)));
        QVERIFY(!cf::hotkey::valid(cf::hotkey::make(cf::hotkey::fromQt(Qt::Key_X, 0), 0)));
    }
    void lenientSettings() {
        // One broken field resets only itself: the rest of the user's settings survive.
        QTemporaryDir d;
        QString p = d.filePath("settings.json");
        QFile f(p);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QString(R"({"clips":"%1","replaySeconds":120,"fps":75,"codec":"vp9","bitrate":24000,"micKey":119})")
                    .arg(d.path())
                    .toUtf8());
        f.close();
        auto s = cf::Settings::load(p);
        QVERIFY(s.validate().isEmpty());
        QCOMPARE(s.clips, d.path());
        QCOMPARE(s.replaySeconds, 120);
        QCOMPARE(s.bitrate, 24000);
        QCOMPARE(s.fps, 60);
        QCOMPARE(s.codec, QString("h264"));
        QCOMPARE(s.micKey, 0); // clashed with the save key (F8)
    }
    void editRoundtrip() {
        QTemporaryDir d;
        QFile f(d.filePath("source.mp4"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("test");
        f.close();
        cf::EditProject p;
        p.source = f.fileName();
        p.segments = {{1, 4, 0.25}, {8, 10, 4}};
        QVERIFY(p.validate().isEmpty());
        QVERIFY(p.save(d.filePath("project.clipforge")));
        auto read = cf::EditProject::load(d.filePath("project.clipforge"));
        QCOMPARE(read.segments.size(), 2);
        QCOMPARE(read.segments[1].speed, 4.0);
        read.segments[0].out = 0;
        QVERIFY(!read.validate().isEmpty());
    }
    void exportGraph() {
        cf::EditProject p;
        p.source = "a path/source.mp4";
        p.segments = {{1, 4, 0.25}, {5, 8, 4}};
        cf::ExportOptions o;
        o.height = 720;
        auto a = cf::MediaJobs::exportArguments(p, "out.mp4", o);
        auto graph = a[a.indexOf("-filter_complex") + 1];
        QVERIFY(graph.contains("atempo=0.5,atempo=0.5"));
        QVERIFY(graph.contains("atempo=2,atempo=2"));
        QVERIFY(graph.contains("concat=n=2:v=1:a=1"));
        QVERIFY(a.contains(p.source));
        QVERIFY(graph.contains("scale=-2:720"));
        // Separate game/microphone tracks are remixed with their own levels.
        p.audioTracks = 3;
        p.micVolume = 0.5;
        graph = cf::MediaJobs::exportArguments(p, "out.mp4", o)[a.indexOf("-filter_complex") + 1];
        QVERIFY(graph.contains("[0:a:1]") && graph.contains("[0:a:2]") && graph.contains("volume=0.5"));
        // Crop and 9:16 are applied once, after the concatenation.
        p.cropX = 0.25;
        p.cropW = 0.5;
        o.vertical = true;
        graph = cf::MediaJobs::exportArguments(p, "out.mp4", o)[a.indexOf("-filter_complex") + 1];
        QVERIFY(graph.contains("[c]null,crop=") && graph.contains("ih*9/16"));
        // A size cap switches to a computed bitrate.
        o = {};
        o.maxMB = 10;
        a = cf::MediaJobs::exportArguments(p, "out.mp4", o);
        QVERIFY(a.contains("-b:v") && !a.contains("-crf"));
        // Animated formats drop the audio.
        o = {};
        o.format = "gif";
        a = cf::MediaJobs::exportArguments(p, "out.gif", o);
        QVERIFY(a[a.indexOf("-filter_complex") + 1].contains("paletteuse") && !a.contains("[a]"));
        o.format = "webp";
        QVERIFY(cf::MediaJobs::exportArguments(p, "out.webp", o).contains("libwebp_anim"));
        p.hasAudio = false;
        o = {};
        o.fps = 30;
        a = cf::MediaJobs::exportArguments(p, "out.mp4", o);
        QVERIFY(!a[a.indexOf("-filter_complex") + 1].contains("[0:a"));
    }
    void trimKeepsOnlyTheTail() {
        const QString ffmpeg = cf::testmedia::tool("ffmpeg");
        if (ffmpeg.isEmpty())
            QSKIP("FFmpeg introuvable");
        const QString tools = QFileInfo(ffmpeg).absolutePath();
        QTemporaryDir d;
        const QString clip = d.filePath("replay.mp4");
        QProcess make;
        // A keyframe every half second, so the tail can be cut without re-encoding.
        make.start(ffmpeg, QStringList{"-v", "error", "-nostdin", "-y"}
                               << cf::testmedia::inputs(QDir(d.path()), 320, 240, 30, 6)
                               << "-c:v" << "libx264" << "-g" << "15" << "-c:a" << "aac" << clip);
        QVERIFY(make.waitForFinished(60000));
        QCOMPARE(make.exitCode(), 0);
        const qint64 fullSize = QFileInfo(clip).size();
        QVERIFY(fullSize > 0);
        cf::MediaJobs jobs(tools, d.filePath("cache"));
        QSignalSpy trimmed(&jobs, &cf::MediaJobs::trimmed);
        QSignalSpy failed(&jobs, &cf::MediaJobs::failure);
        jobs.trimTail(clip, 2);
        QVERIFY(trimmed.wait(60000));
        QCOMPARE(failed.count(), 0);
        QVERIFY(QFileInfo(clip).size() > 0);
        QVERIFY(QFileInfo(clip).size() < fullSize);
        // Neither the shortened copy nor the set-aside original may be left behind.
        QCOMPARE(QDir(d.path()).entryList({".clipforge-*"}, QDir::Files | QDir::Hidden).size(), 0);
    }
    void libraryPersistence() {
        QTemporaryDir d;
        QString db = d.filePath("library.sqlite"), video = d.filePath("clip.mp4");
        QFile f(video);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("bytes");
        f.close();
        {
            cf::ClipModel model(db);
            QVERIFY(model.isOpen());
            model.upsert({{"path", video},
                          {"name", "Victory"},
                          {"duration", 15.0},
                          {"size", 5},
                          {"created", "2026-10-18"},
                          {"game", "Test"}});
            QCOMPARE(model.count(), 1);
            QCOMPARE(model.gameList().size(), 1);
            model.filterGame("Other");
            QCOMPARE(model.count(), 0);
            model.filterGame("*");
            QCOMPARE(model.count(), 1);
            int id = model.get(0)["id"].toInt();
            QCOMPARE(model.tagMany({id}, "ace"), 1);
            QVERIFY(model.get(0)["tags"].toString().contains("ace"));
            QVERIFY(model.favorite(id, true));
            QVERIFY(model.tags(id, "finale"));
            model.filter("finale", "created", true);
            QCOMPARE(model.count(), 1);
            model.filter("missing");
            QCOMPARE(model.count(), 0);
            model.filter("%");
            QCOMPARE(model.count(), 0);
            model.filter("");
            QVERIFY(model.rename(id, "Victory_final"));
            QCOMPARE(model.get(0)["name"].toString(), QString("Victory_final"));
            model.filter("y_f");
            QCOMPARE(model.count(), 1);
            model.filter("");
            QVERIFY(model.favorite(id, false));
            QCOMPARE(model.data(model.index(0), cf::ClipModel::Favorite).toBool(), false);
        }
        {
            // A clip saved with no detected game must show under "Sans jeu" (empty game filter).
            QString noGame = d.filePath("nogame.mp4");
            QFile g(noGame);
            QVERIFY(g.open(QIODevice::WriteOnly));
            g.write("bytes");
            g.close();
            cf::ClipModel model(db);
            model.upsert({{"path", noGame},
                          {"name", "Menu"},
                          {"duration", 5.0},
                          {"size", 5},
                          {"created", "2026-10-19"}});
            model.upsert({{"path", d.filePath("nullgame.mp4")},
                          {"name", "Lobby"},
                          {"duration", 5.0},
                          {"size", 5},
                          {"created", "2026-10-20"},
                          {"game", QString()}});
            QCOMPARE(model.count(), 3);
            const auto games = model.gameList();
            QCOMPARE(games.size(), 2);
            bool sansJeu = false;
            for (const auto &entry : games) {
                const auto map = entry.toMap();
                if (map["game"].toString().isEmpty()) {
                    sansJeu = true;
                    QCOMPARE(map["count"].toInt(), 2);
                }
            }
            QVERIFY(sansJeu);
            model.filterGame("");
            QCOMPARE(model.count(), 2);
            model.filterGame("*");
            QVERIFY(QFile::remove(noGame)); // so remove() below never touches the recycle bin
            for (int i = model.count() - 1; i >= 0; --i)
                if (model.get(i)["name"].toString() != "Victory_final")
                    QVERIFY(model.remove(model.get(i)["id"].toInt()));
            QCOMPARE(model.count(), 1);
        }
        {
            cf::ClipModel model(db);
            QCOMPARE(model.count(), 1);
            video = model.get(0)["path"].toString();
            QVERIFY(QFile::remove(video));
            model.reload();
            QVERIFY(model.data(model.index(0), cf::ClipModel::Missing).toBool());
            QVERIFY(model.remove(model.get(0)["id"].toInt()));
            QCOMPARE(model.count(), 0);
        }
    }
};
QTEST_GUILESS_MAIN(CoreTests)
#include "CoreTests.moc"

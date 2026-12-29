// Montage effects, texts, best-of, kill statistics and phone sharing. Videos are really rendered and measured.
#include "SyntheticMedia.h"
#include "editor/KillFocus.h"
#include "export/CaptionTrack.h"
#include "export/ExportArguments.h"
#include "export/MediaJobs.h"
#include "export/SlideshowExport.h"
#include "library/BestOf.h"
#include "library/ClipModel.h"
#include "library/KillStats.h"
#include "share/PhoneShare.h"
#include "share/QrCode.h"
#include <QImage>
#include <QProcess>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>
using namespace cf;
class ShareTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString ffmpeg_, tools_, clip_;
    QByteArray run(const QString &name, const QStringList &args) {
        QProcess p;
        p.start(tools_ + "/" + name + ".exe", args);
        p.waitForFinished(60000);
        const auto error = p.readAllStandardError();
        if (p.exitCode())
            qWarning().noquote() << name << error.right(900);
        return p.readAllStandardOutput();
    }
    double seconds(const QString &file) {
        return run("ffprobe", {"-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", file}).trimmed().toDouble();
    }
    QImage picture(const QString &file, double at) {
        const QString out = dir_.filePath("picture.png");
        QFile::remove(out);
        run("ffmpeg", {"-v", "error", "-nostdin", "-y", "-i", file, "-ss", QString::number(at), "-frames:v", "1", out});
        return QImage(out).convertToFormat(QImage::Format_RGB32);
    }
    EditProject project(double in = 0, double out = 6) {
        EditProject p;
        p.source = clip_;
        p.frame = {320, 240};
        p.segments = {{in, out, 1}};
        return p;
    }
    QString render(const EditProject &p, const ExportOptions &o, const QString &name) {
        MediaJobs jobs(tools_, dir_.filePath("cache"));
        QSignalSpy done(&jobs, &MediaJobs::exported), failed(&jobs, &MediaJobs::failure);
        const QString out = dir_.filePath(name);
        if (!jobs.exportVideo(p, out, o) || (!done.count() && !done.wait(60000))) {
            qWarning() << failed;
            return {};
        }
        return out;
    }
    static QVariantMap clip(const QString &created, double duration, QVariantList kills, const QString &game = "Jeu") {
        return {{"path", created}, {"created", created}, {"duration", duration}, {"kills", kills}, {"game", game}, {"favorite", 0}};
    }
  private slots:
    void initTestCase() {
        ffmpeg_ = testmedia::tool("ffmpeg");
        if (ffmpeg_.isEmpty())
            QSKIP("FFmpeg introuvable");
        tools_ = QFileInfo(ffmpeg_).absolutePath();
        clip_ = dir_.filePath("clip.mp4");
        QProcess make; // a keyframe every two seconds, as in a replay
        make.start(ffmpeg_, QStringList{"-v", "error", "-nostdin", "-y"} << testmedia::inputs(QDir(dir_.path()), 320, 240, 30, 6)
                                                                         << "-c:v" << "libx264" << "-g" << "60" << "-c:a" << "aac" << clip_);
        QVERIFY(make.waitForFinished(60000));
        QCOMPARE(make.exitCode(), 0);
    }
    void killFocusCutsAndRestores() {
        auto p = project();
        QVERIFY(addKillFocus(p, 3));
        QCOMPARE(p.segments.size(), 3);
        QCOMPARE(p.segments[1].in, 2.4);
        QCOMPARE(p.segments[1].out, 3.9);
        QVERIFY(p.segments[1].speed < 1 && p.segments[1].zoom > 1);
        QVERIFY(p.validate().isEmpty());
        QVERIFY(!addKillFocus(p, 3));
        QCOMPARE(focusedSegment(p, 3), 1);
        QVERIFY(removeKillFocus(p, 3));
        QCOMPARE(p.segments.size(), 1);
        QCOMPARE(p.segments[0].in, 0.0);
        QCOMPARE(p.segments[0].out, 6.0);
        // At the very start there is nothing to leave before it.
        QVERIFY(addKillFocus(p, 0.2));
        QCOMPARE(p.segments.size(), 2);
        QVERIFY(!addKillFocus(p, 50));
        const auto read = EditProject::fromJson(p.json());
        QCOMPARE(read.segments[0].zoom, p.segments[0].zoom);
    }
    void zoomIsRendered() {
        auto p = project(1, 5);
        const auto plain = render(p, {.fps = 30}, "plain.mp4");
        p.segments[0].zoom = 2;
        const auto zoomed = render(p, {.fps = 30}, "zoomed.mp4");
        QVERIFY(!plain.isEmpty() && !zoomed.isEmpty());
        QVERIFY(std::abs(seconds(zoomed) - 4) < 0.1);
        QCOMPARE(picture(zoomed, 2).size(), QSize(320, 240));
        // The first picture is not enlarged yet; in the middle, the pixel at a quarter is the one near the centre.
        const auto grey = [](const QImage &i, int x, int y) { return qGray(i.pixel(x, y)); };
        const auto a0 = picture(plain, 0), b0 = picture(zoomed, 0), a = picture(plain, 2), b = picture(zoomed, 2);
        QVERIFY(std::abs(grey(a0, 40, 30) - grey(b0, 40, 30)) < 12);
        QVERIFY2(std::abs(grey(a, 120, 90) - grey(b, 80, 60)) < 16, qPrintable(QString("%1 %2").arg(grey(a, 120, 90)).arg(grey(b, 80, 60))));
        QVERIFY(std::abs(grey(a, 80, 60) - grey(b, 80, 60)) > 30);
    }
    void slowMotionLasts() {
        auto p = project();
        QVERIFY(addKillFocus(p, 3));
        const auto out = render(p, {.fps = 30}, "slow.mp4");
        QVERIFY(!out.isEmpty());
        QVERIFY2(std::abs(seconds(out) - 7.5) < 0.15, qPrintable(QString::number(seconds(out))));
    }
    void losslessKeepsTheStream() {
        QCOMPARE(project(2, 5).losslessObstacle(), QString());
        const auto out = render(project(2, 5), {.codec = "copy"}, "lossless.mp4");
        QVERIFY(!out.isEmpty());
        QVERIFY2(std::abs(seconds(out) - 3) < 0.15, qPrintable(QString::number(seconds(out))));
        // Same pictures as the original, to the pixel.
        QCOMPARE(picture(out, 0), picture(clip_, 2));
        // Between two keyframes it starts at the one before, never after the asked moment.
        const auto late = render(project(3, 5), {.codec = "copy"}, "late.mp4");
        QVERIFY2(seconds(late) >= 2 && seconds(late) < 3.2, qPrintable(QString::number(seconds(late))));
        auto p = project();
        p.segments[0].speed = 2;
        QVERIFY(!p.losslessObstacle().isEmpty());
        MediaJobs jobs(tools_, dir_.filePath("cache"));
        QVERIFY(!jobs.exportVideo(p, dir_.filePath("no.mp4"), {.codec = "copy"}));
    }
    void captionsFollowTheMontage() {
        auto p = project();
        p.segments = {{4, 6, 1}, {0, 2, 0.5}};
        p.captions = {{"Un", 1, 5}, {"Deux", 0.5, 1.5}};
        const auto spans = captionSpans(p); // 0-1 Un · 1-3 rien · 3-4 Deux · 4-5 Un+Deux · 5-6 Un
        QCOMPARE(spans.size(), 5);
        QCOMPARE(spans[0].shown, QVector<int>{0});
        QCOMPARE(spans[0].to, 1.0);
        QVERIFY(spans[1].shown.isEmpty());
        QCOMPARE(spans[2].from, 3.0);
        QCOMPARE(spans[2].shown, QVector<int>{1});
        QCOMPARE(spans[3].shown, (QVector<int>{0, 1}));
        QCOMPARE(spans[4].to, 6.0);
        QVERIFY(p.validate().isEmpty());
        QCOMPARE(EditProject::fromJson(p.json()).captions.size(), 2);
    }
    void captionsAreRendered() {
        auto p = project();
        p.captions = {{"KILL !", 2, 4, 0.5, 0.15, 1}};
        const auto out = render(p, {.fps = 30}, "text.mp4");
        QVERIFY(!out.isEmpty());
        const auto dark = [&](double at) {
            const auto i = picture(out, at);
            int n = 0;
            for (int x = 110; x < 210; ++x)
                for (int y = 100; y < 140; ++y)
                    n += qGray(i.pixel(x, y)) < 60;
            return n;
        };
        const int before = dark(1), during = dark(3), after = dark(5);
        QVERIFY2(during > before + 500 && during > after + 500, qPrintable(QString("%1 %2 %3").arg(before).arg(during).arg(after)));
        // The texts are drawn for the size that FFmpeg really gives.
        for (const ExportOptions &o : {ExportOptions{.height = 1080, .fps = 30, .vertical = true}, ExportOptions{.height = 480, .fps = 30}, ExportOptions{.fps = 30}}) {
            auto q = project(0, 0.5);
            q.cropW = 0.7;
            const auto file = render(q, o, QString("size-%1-%2.mp4").arg(o.height).arg(o.vertical));
            QCOMPARE(picture(file, 0).size(), exportSize(q, o));
        }
    }
    void bestMomentsAreChosen() {
        const QVariantList clips{clip("2026-01-02T20:10:00.000", 30, {5.0, 8.0, 25.0}), clip("2026-01-02T20:00:00.000", 20, {10.0}),
                                 clip("2026-01-02T20:10:10.000", 30, {15.0})}; // the last one shows the 25 s kill again
        auto best = bestMoments(clips);
        QCOMPARE(best.size(), 3);
        QCOMPARE(best[0].toMap()["path"].toString(), QString("2026-01-02T20:00:00.000"));
        QCOMPARE(best[1].toMap()["kills"].toInt(), 2);
        QCOMPARE(best[1].toMap()["title"].toString(), QString("Double kill"));
        QCOMPARE(best[1].toMap()["from"].toDouble(), 1.0);
        QCOMPARE(best[1].toMap()["duration"].toDouble(), 9.0);
        best = bestMoments(clips, {.longest = 10});
        QCOMPARE(best.size(), 1);
        QCOMPARE(best[0].toMap()["kills"].toInt(), 2);
        QVERIFY(bestMoments({}).isEmpty());
    }
    void bestOfIsRendered() {
        SlideshowExport out(tools_);
        QSignalSpy done(&out, &SlideshowExport::finished);
        const QString file = dir_.filePath("best.mp4");
        QVariantMap a{{"path", clip_}, {"from", 1.0}, {"duration", 2.0}, {"title", "Double kill"}, {"subtitle", "Jeu"}};
        auto b = a;
        b["from"] = 3.5;
        b["duration"] = 1.5;
        QVERIFY(out.start({a, b}, {}, file, 60));
        QVERIFY(done.wait(60000));
        QVERIFY2(done[0][1].toBool(), qPrintable(done[0][2].toString()));
        QVERIFY2(std::abs(seconds(file) - 3.5) < 0.15, qPrintable(QString::number(seconds(file))));
        QCOMPARE(run("ffprobe", {"-v", "error", "-select_streams", "v", "-show_entries", "stream=height,r_frame_rate", "-of", "csv=p=0", file}).trimmed(),
                 QByteArray("1080,60/1"));
    }
    void killsAreSummarized() {
        const auto now = QDateTime(QDate(2026, 1, 15), QTime(22, 0));
        const auto at = [](int day, int hour, int minute, int second = 0) {
            return QDateTime(QDate(2026, 1, day), QTime(hour, minute, second)).toMSecsSinceEpoch();
        };
        const auto s = summarizeKills({{at(15, 20, 0), "A"}, {at(15, 20, 0, 5), "A"}, {at(15, 20, 0, 12), "A"}, {at(15, 20, 50), "A"},
                                       {at(15, 21, 55), "A"}, {at(5, 10, 0), "B"}, {at(1, 10, 0), "B"}},
                                      now);
        QCOMPARE(s["total"].toInt(), 7);
        QCOMPARE(s["week"].toInt(), 5);
        QCOMPARE(s["before"].toInt(), 1);
        QCOMPARE(s["sessions"].toInt(), 4);
        QCOMPARE(s["bestStreak"].toMap()["kills"].toInt(), 3);
        QCOMPARE(s["bestSession"].toMap()["kills"].toInt(), 4);
        QCOMPARE(s["bestDay"].toMap()["kills"].toInt(), 5);
        const auto games = s["games"].toList();
        QCOMPARE(games[0].toMap()["game"].toString(), QString("A"));
        QCOMPARE(games[0].toMap()["average"].toDouble(), 2.5);
        QCOMPARE(s["days"].toList().size(), 14);
        QCOMPARE(s["days"].toList().last().toMap()["kills"].toInt(), 5);
        QVERIFY(summarizeKills({}, now)["bestDay"].toMap().isEmpty());
    }
    void killHistoryIsKept() {
        const QString db = dir_.filePath("library.sqlite");
        const auto end = QDateTime::currentDateTime().addSecs(-60);
        {
            ClipModel m(db);
            QVERIFY(m.logKill(end.toMSecsSinceEpoch(), "Jeu"));
            QVERIFY(!m.logKill(end.toMSecsSinceEpoch() + 100, "Jeu"));
            QFile video(dir_.filePath("kills.mp4"));
            QVERIFY(video.open(QIODevice::WriteOnly) && video.write("x") == 1);
            video.close();
            m.upsert({{"path", video.fileName()}, {"name", "kills"}, {"duration", 20.0}, {"size", 1}, {"created", end.toString(Qt::ISODateWithMs)},
                      {"game", "Jeu"}, {"kills", "[5,12]"}});
            QCOMPARE(m.killStats()["clip"].toMap()["name"].toString(), QString("kills"));
            QCOMPARE(m.killStats()["total"].toInt(), 1);
        }
        { // a library from before the history: it is filled with the kills of the clips
            QSqlDatabase d = QSqlDatabase::addDatabase("QSQLITE", "old");
            d.setDatabaseName(db);
            QVERIFY(d.open());
            d.exec("DROP TABLE kill_log");
            d.exec("PRAGMA user_version=4");
            d.close();
        }
        QSqlDatabase::removeDatabase("old");
        ClipModel m(db);
        QCOMPARE(m.killStats()["total"].toInt(), 2);
    }
    void qrCodes() { // read back by a real decoder in scripts/test_qr.py; here, the shape
        const auto small = QrCode::encode("HTTP");
        QCOMPARE(small.size, 21);
        QCOMPARE(QrCode::encode("http://192.168.100.200:65535/abcdefghijklmnopqrstuv").size, 33);
        QCOMPARE(QrCode::encode(QByteArray(200, 'a')).size, 0);
        const auto folder = qEnvironmentVariable("CLIPFORGE_TEST_OUTPUT");
        if (!folder.isEmpty())
            for (int n : {1, 14, 15, 26, 27, 42, 43, 62, 63, 84, 85, 106}) {
                QByteArray text;
                for (int i = 0; i < n; ++i)
                    text += char('!' + (i * 37 + n) % 90);
                QVERIFY(QrCode::encode(text).image(6).save(folder + QString("/qr-%1.png").arg(n)));
            }
    }
    void phoneGetsOnlyItsVideo() {
        PhoneShare share;
        QVERIFY(share.start(clip_, "Mon <clip>", QHostAddress::LocalHost));
        QVERIFY(share.code().startsWith("data:image/png"));
        const QUrl url(share.url());
        auto ask = [&](const QByteArray &path, const QByteArray &more = {}, const QByteArray &method = "GET") {
            QTcpSocket s;
            s.connectToHost(url.host(), quint16(url.port()));
            QByteArray all;
            if (!s.waitForConnected(3000))
                return all;
            s.write(method + " " + path + " HTTP/1.1\r\nHost: x\r\n" + more + "\r\n");
            QElapsedTimer t;
            t.start();
            while (s.state() != QAbstractSocket::UnconnectedState && t.elapsed() < 5000) {
                QTest::qWait(5);
                all += s.readAll();
            }
            return all + s.readAll();
        };
        QFile original(clip_);
        QVERIFY(original.open(QIODevice::ReadOnly));
        const QByteArray video = original.readAll(), page = url.path().toLatin1();
        auto body = [](const QByteArray &r) { return r.mid(r.indexOf("\r\n\r\n") + 4); };
        for (const QByteArray &wrong : {QByteArray("/"), QByteArray("/../../Windows/win.ini"), page + "/../x", page + "x", page + "/video.mp4/..", QByteArray("/video.mp4")})
            QVERIFY2(ask(wrong).startsWith("HTTP/1.1 404"), wrong);
        QVERIFY(ask(page, {}, "POST").startsWith("HTTP/1.1 405"));
        QVERIFY(!share.opened());
        const auto html = ask(page);
        QVERIFY(html.startsWith("HTTP/1.1 200") && html.contains("Mon &lt;clip&gt;") && !html.contains("Mon <clip>"));
        QVERIFY(share.opened());
        QCOMPARE(body(ask(page + "/video.mp4")), video);
        QCOMPARE(share.progress(), 0.0); // watching is not saving
        const auto piece = ask(page + "/video.mp4", "Range: bytes=10-109\r\n");
        QVERIFY(piece.startsWith("HTTP/1.1 206") && piece.contains("Content-Range: bytes 10-109/" + QByteArray::number(video.size())));
        QCOMPARE(body(piece), video.mid(10, 100));
        QCOMPARE(body(ask(page + "/video.mp4", "Range: bytes=-50\r\n")), video.right(50));
        QVERIFY(ask(page + "/video.mp4", "Range: bytes=99999999-\r\n").startsWith("HTTP/1.1 416"));
        QCOMPARE(body(ask(page + "/video.mp4", {}, "HEAD")), QByteArray());
        QCOMPARE(body(ask(page + "/video.mp4?download")), video);
        QCOMPARE(share.progress(), 1.0);
        share.stop();
        QVERIFY(!share.active() && ask(page).isEmpty());
    }
};
QTEST_MAIN(ShareTests)
#include "ShareTests.moc"

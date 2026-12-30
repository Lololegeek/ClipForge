// Every kind of export, really rendered from and to a folder with an accent, an apostrophe and spaces; the files
// are then opened and measured.
#include "SyntheticMedia.h"
#include "export/ExportArguments.h"
#include "export/MediaJobs.h"
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtEndian>
#include <QtTest>
using namespace cf;
namespace {
constexpr int kWidth = 640, kHeight = 360, kFps = 30, kSeconds = 3;
const QColor kBadge(255, 0, 255); // absent from the grey source

// What an animated WebP holds. FFmpeg 7 writes them but cannot read them back.
struct WebP {
    QSize size;
    int frames = 0, milliseconds = 0, loops = -1;
    QByteArray first; // the first picture, as a still WebP
};
WebP readWebP(const QString &path) {
    WebP w;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return w;
    const QByteArray d = f.readAll();
    if (!d.startsWith("RIFF") || d.mid(8, 4) != "WEBP")
        return w;
    const auto u24 = [&](qsizetype at) { return uchar(d[at]) | uchar(d[at + 1]) << 8 | uchar(d[at + 2]) << 16; };
    const auto u32 = [&](qsizetype at) { return qsizetype(qFromLittleEndian<quint32>(d.constData() + at)); };
    for (qsizetype at = 12; at + 8 <= d.size();) {
        const QByteArray id = d.mid(at, 4);
        const qsizetype size = u32(at + 4), body = at + 8;
        if (body + size > d.size())
            return {}; // truncated file
        if (id == "VP8X") {
            w.size = {u24(body + 4) + 1, u24(body + 7) + 1};
        } else if (id == "ANIM") {
            w.loops = uchar(d[body + 4]) | uchar(d[body + 5]) << 8;
        } else if (id == "ANMF") {
            ++w.frames;
            w.milliseconds += u24(body + 12);
            for (qsizetype sub = body + 16; w.first.isEmpty() && sub + 8 <= body + size; sub += 8 + u32(sub + 4) + (u32(sub + 4) & 1))
                if (d.mid(sub, 4).startsWith("VP8")) {
                    const QByteArray picture = d.mid(sub, 8 + u32(sub + 4) + (u32(sub + 4) & 1));
                    QByteArray length(4, '\0');
                    qToLittleEndian(quint32(picture.size() + 4), length.data());
                    w.first = "RIFF" + length + "WEBP" + picture;
                }
        }
        at = body + size + (size & 1);
    }
    return w;
}
// Mean difference of brightness, 0 to 255. Two unrelated pictures of the source are more than 40 apart.
double distance(const QImage &a, const QImage &b) {
    if (a.isNull() || a.size() != b.size())
        return 255;
    double sum = 0;
    for (int y = 0; y < a.height(); ++y)
        for (int x = 0; x < a.width(); ++x)
            sum += std::abs(qGray(a.pixel(x, y)) - qGray(b.pixel(x, y)));
    return sum / (double(a.width()) * a.height());
}
// Where the badge is drawn; empty when it is not there.
QRect badgeIn(const QImage &i) {
    QRect found;
    for (int y = 0; y < i.height(); ++y)
        for (int x = 0; x < i.width(); ++x) {
            const QColor c = i.pixelColor(x, y);
            if (c.red() > 180 && c.blue() > 180 && c.green() < 90)
                found |= QRect(x, y, 1, 1);
        }
    return found;
}
} // namespace
class ExportTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir_{QDir::tempPath() + QStringLiteral("/Clips d'été à Zoé XXXXXX")};
    QString tools_, clip_;
    QByteArray run(const QString &name, const QStringList &args) {
        QProcess p;
        p.start(tools_ + "/" + name + ".exe", args);
        p.waitForFinished(60000);
        const auto error = p.readAllStandardError();
        if (p.exitCode())
            qWarning().noquote() << name << error.right(900);
        return p.readAllStandardOutput();
    }
    QImage picture(const QString &file, double at) {
        const QString out = dir_.filePath("image é.png");
        QFile::remove(out);
        run("ffmpeg", {"-v", "error", "-nostdin", "-y", "-i", file, "-ss", QString::number(at), "-frames:v", "1", out});
        return QImage(out).convertToFormat(QImage::Format_RGB32);
    }
    QJsonObject stream(const QString &file, const QString &type) {
        const auto root = QJsonDocument::fromJson(run("ffprobe", {"-v", "error", "-count_frames", "-show_streams", "-of", "json", file})).object();
        for (const auto value : root["streams"].toArray())
            if (value.toObject()["codec_type"].toString() == type)
                return value.toObject();
        return {};
    }
    double seconds(const QString &file) {
        return run("ffprobe", {"-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", file}).trimmed().toDouble();
    }
    EditProject project(double in = 0.5, double out = 2.5) {
        EditProject p;
        p.source = clip_;
        p.frame = {kWidth, kHeight};
        p.segments = {{in, out, 1}};
        return p;
    }
    QString render(const EditProject &p, const ExportOptions &o, const QString &name) {
        MediaJobs jobs(tools_, dir_.filePath("cache"));
        QSignalSpy done(&jobs, &MediaJobs::exported), failed(&jobs, &MediaJobs::failure);
        const QString out = dir_.filePath(name + "." + o.format);
        if (!jobs.exportVideo(p, out, o) || (!done.count() && !done.wait(120000))) {
            qWarning() << failed;
            return {};
        }
        return done[0][0].toString() == out && QFileInfo(out).size() > 0 ? out : QString();
    }
    QString badge() {
        QImage i(200, 96, QImage::Format_ARGB32); // about the size of the real one
        i.fill(kBadge);
        const QString path = dir_.filePath("filigrane é.png");
        return i.save(path) ? path : QString();
    }
  private slots:
    void initTestCase() {
        QVERIFY(dir_.isValid());
        const QString ffmpeg = testmedia::tool("ffmpeg");
        if (ffmpeg.isEmpty())
            QSKIP("FFmpeg introuvable");
        tools_ = QFileInfo(ffmpeg).absolutePath();
        clip_ = dir_.filePath("Défaite épique.mp4");
        QProcess make;
        make.start(ffmpeg, QStringList{"-v", "error", "-nostdin", "-y"}
                               << testmedia::inputs(QDir(dir_.path()), kWidth, kHeight, kFps, kSeconds) << "-c:v" << "libx264" << "-crf"
                               << "12" << "-g" << "30" << "-c:a" << "aac" << clip_);
        QVERIFY(make.waitForFinished(60000));
        QCOMPARE(make.exitCode(), 0);
        QVERIFY(distance(picture(clip_, 0.5), picture(clip_, 1.5)) > 40);
    }
    void accentedClipIsImported() {
        MediaJobs jobs(tools_, dir_.filePath("vignettes à part"));
        QSignalSpy imported(&jobs, &MediaJobs::imported), images(&jobs, &MediaJobs::thumbnail), failed(&jobs, &MediaJobs::failure);
        QSignalSpy snapshots(&jobs, &MediaJobs::snapshotReady);
        jobs.import(clip_);
        QTRY_VERIFY_WITH_TIMEOUT(images.count() + failed.count() > 0, 30000);
        QCOMPARE(failed.count(), 0);
        QCOMPARE(imported[0][0].toMap()["path"].toString(), clip_);
        QCOMPARE(imported[0][0].toMap()["name"].toString(), QString("Défaite épique"));
        QVERIFY(!QImage(images[0][1].toString()).isNull());
        const QString still = dir_.filePath("Captures été/Défaite 1,00s.png");
        jobs.snapshot(clip_, 1, still);
        QTRY_VERIFY_WITH_TIMEOUT(snapshots.count() + failed.count() > 0, 30000);
        QCOMPARE(failed.count(), 0);
        QCOMPARE(QImage(still).size(), QSize(kWidth, kHeight));
    }
    void gif() {
        const ExportOptions o{.height = 180, .fps = 15, .format = "gif"};
        const auto out = render(project(), o, "animé");
        QVERIFY(!out.isEmpty());
        const auto video = stream(out, "video");
        QCOMPARE(video["codec_name"].toString(), QString("gif"));
        QCOMPARE(QSize(video["width"].toInt(), video["height"].toInt()), QSize(320, 180));
        QCOMPARE(video["nb_read_frames"].toString().toInt(), 30);
        QVERIFY(stream(out, "audio").isEmpty());
        QVERIFY2(std::abs(seconds(out) - 2) < 0.15, qPrintable(QString::number(seconds(out))));
        QFile f(out);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const auto data = f.readAll();
        QVERIFY(data.startsWith("GIF89a"));
        QVERIFY(data.contains(QByteArray("NETSCAPE2.0\x03\x01\x00\x00", 15))); // plays in a loop, for ever
        for (double at : {0.0, 1.0}) {
            const auto expected = picture(clip_, 0.5 + at).scaled(320, 180, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            const double d = distance(picture(out, at), expected);
            QVERIFY2(d < 16, qPrintable(QString("%1 s: %2").arg(at).arg(d)));
        }
    }
    void webp() {
        const ExportOptions o{.height = 180, .fps = 20, .format = "webp"};
        const auto out = render(project(), o, "animé");
        QVERIFY(!out.isEmpty());
        const auto w = readWebP(out);
        QCOMPARE(w.size, QSize(320, 180));
        QCOMPARE(w.loops, 0); // for ever
        QVERIFY2(w.frames >= 39 && w.frames <= 41, qPrintable(QString::number(w.frames)));
        QVERIFY2(std::abs(w.milliseconds - 2000) < 100, qPrintable(QString::number(w.milliseconds)));
        QFile still(dir_.filePath("première.webp"));
        QVERIFY(still.open(QIODevice::WriteOnly) && still.write(w.first) > 0);
        still.close();
        const auto expected = picture(clip_, 0.5).scaled(320, 180, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const double d = distance(picture(still.fileName(), 0), expected);
        QVERIFY2(d < 16, qPrintable(QString::number(d)));
    }
    void hevc() {
        const auto out = render(project(), {.fps = kFps, .codec = "hevc"}, "hevc");
        QVERIFY(!out.isEmpty());
        const auto video = stream(out, "video");
        QCOMPARE(video["codec_name"].toString(), QString("hevc"));
        QCOMPARE(video["pix_fmt"].toString(), QString("yuv420p"));
        QCOMPARE(video["nb_read_frames"].toString().toInt(), 60);
        QCOMPARE(stream(out, "audio")["codec_name"].toString(), QString("aac"));
        QVERIFY2(std::abs(seconds(out) - 2) < 0.1, qPrintable(QString::number(seconds(out))));
        for (double at : {0.0, 1.0}) {
            const double d = distance(picture(out, at), picture(clip_, 0.5 + at));
            QVERIFY2(d < 8, qPrintable(QString("%1 s: %2").arg(at).arg(d)));
        }
        // iPhone and Mac only play HEVC under this name; FFmpeg writes "hev1" by default.
        QCOMPARE(video["codec_tag_string"].toString(), QString("hvc1"));
    }
    void cropKeepsTheChosenPart() {
        auto p = project();
        p.cropX = 0.25;
        p.cropY = 0.5;
        p.cropW = 0.5;
        p.cropH = 0.5;
        const auto whole = picture(clip_, 1.5);
        for (const QString format : {"mp4", "gif"}) {
            const auto out = render(p, {.fps = kFps, .format = format}, "cadre");
            QVERIFY(!out.isEmpty());
            const auto shown = picture(out, 1);
            QCOMPARE(shown.size(), QSize(320, 180));
            const double right = distance(shown, whole.copy(160, 180, 320, 180)), wrong = distance(shown, whole.copy(0, 0, 320, 180));
            QVERIFY2(right < 16 && wrong > 30, qPrintable(QString("%1: %2 %3").arg(format).arg(right).arg(wrong)));
        }
        // 9:16 around a frame of the same shape: nothing more is cut.
        p = project();
        p.cropX = 0.5;
        p.cropW = 9.0 / 16 * kHeight / kWidth;
        const ExportOptions vertical{.height = 640, .fps = kFps, .vertical = true};
        const auto shown = picture(render(p, vertical, "vertical"), 1);
        QCOMPARE(shown.size(), exportSize(p, vertical));
        const auto part = whole.copy(320, 0, 202, kHeight).scaled(shown.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const double d = distance(shown, part);
        QVERIFY2(d < 16, qPrintable(QString::number(d)));
    }
    void watermarkIsInItsCorner_data() {
        QTest::addColumn<QString>("format");
        QTest::addColumn<int>("height");
        QTest::addColumn<int>("corner");
        QTest::newRow("haut gauche") << "mp4" << 1080 << 0;
        QTest::newRow("haut droite") << "mp4" << 720 << 1;
        QTest::newRow("bas gauche") << "mp4" << 720 << 2;
        QTest::newRow("bas droite") << "mp4" << 720 << 3;
        QTest::newRow("gif") << "gif" << 360 << 3;
        QTest::newRow("taille d'origine") << "mp4" << 0 << 3;
    }
    void watermarkIsInItsCorner() {
        QFETCH(QString, format);
        QFETCH(int, height);
        QFETCH(int, corner);
        ExportOptions o{.height = height, .fps = 15, .format = format};
        o.watermark = badge();
        o.watermarkCorner = corner;
        QVERIFY(!o.watermark.isEmpty());
        const auto out = render(project(1, 1.5), o, QString("filigrane %1 %2").arg(height).arg(corner));
        QVERIFY(!out.isEmpty());
        const auto shown = picture(out, 0.2);
        QCOMPARE(shown.size(), exportSize(project(), o));
        const auto at = badgeIn(shown);
        const auto text = QString("%1,%2 %3x%4").arg(at.x()).arg(at.y()).arg(at.width()).arg(at.height());
        // Same share of the picture at every size: 96 pixels of a 1080p frame.
        const double scale = shown.height() / 1080.0;
        QVERIFY2(std::abs(at.width() - 200 * scale) < 5 && std::abs(at.height() - 96 * scale) < 5, qPrintable(text));
        const int side = corner % 2 ? shown.width() - at.right() - 1 : at.x(), edge = corner < 2 ? at.y() : shown.height() - at.bottom() - 1;
        QVERIFY2(std::abs(side - shown.width() * 0.02) < 5 && std::abs(edge - shown.height() * 0.03) < 5, qPrintable(text));
        QVERIFY(badgeIn(picture(clip_, 1.2)).isEmpty());
    }
};
QTEST_GUILESS_MAIN(ExportTests)
#include "ExportTests.moc"

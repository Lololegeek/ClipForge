#include "archive/ClipArchive.h"
#include "archive/Packing.h"
#include "editor/EditProject.h"
#include "export/MediaJobs.h"
#include <QFile>
#include <QJsonDocument>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>
using namespace cf::archive;
class ArchiveTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;

    // Fake Matroska payload: the EBML magic, then bytes that differ at every position.
    QString payload(int size = 300000) {
        QByteArray data = QByteArray::fromHex("1a45dfa3");
        while (data.size() < size)
            data.append(char(data.size() * 31 % 251));
        const QString path = dir_.filePath(QString("payload-%1.mkv").arg(size));
        QFile f(path);
        f.open(QIODevice::WriteOnly);
        f.write(data);
        return path;
    }
    static void flipByte(const QString &path, qint64 at) {
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadWrite));
        f.seek(at);
        char c = 0;
        f.getChar(&c);
        f.seek(at);
        f.putChar(char(c ^ 0x40));
    }

  private slots:
    void crc32KnownValue() {
        QCOMPARE(crc32("123456789"), quint32(0xCBF43926));
    }
    void roundTrip() {
        const QString dest = dir_.filePath("a.cfclip");
        QString error;
        QVERIFY2(write(payload(), {{"game", "Valorant"}}, dest, &error), qPrintable(error));
        const auto i = read(dest, &error);
        QVERIFY2(i.has_value(), qPrintable(error));
        QCOMPARE(i->version, quint16(1));
        QCOMPARE(i->payloadOffset, qint64(kHeaderSize));
        QCOMPARE(i->payloadSize, qint64(300000));
        QCOMPARE(i->metadata["game"].toString(), QString("Valorant"));
        QCOMPARE(i->metadata["payload"].toObject()["size"].toInteger(), 300000);
        QVERIFY(verify(dest, &error));
        // Never overwrites, and refuses anything that is not Matroska.
        QVERIFY(!write(payload(), {}, dest, &error));
        QFile txt(dir_.filePath("not.mkv"));
        txt.open(QIODevice::WriteOnly);
        txt.write("hello world");
        txt.close();
        QVERIFY(!write(txt.fileName(), {}, dir_.filePath("b.cfclip"), &error));
        QVERIFY(!QFile::exists(dir_.filePath("b.cfclip")));
    }
    void detectsDamage() {
        const QString dest = dir_.filePath("damaged.cfclip");
        QVERIFY(write(payload(), {}, dest));
        QFile::copy(dest, dest + ".header.cfclip");
        flipByte(dest + ".header.cfclip", 20); // payload offset field
        QString error;
        QVERIFY(!read(dest + ".header.cfclip", &error));
        QVERIFY(error.contains("En-tête"));
        flipByte(dest, kHeaderSize + 1000); // inside the video
        QVERIFY(read(dest).has_value());
        QVERIFY(!verify(dest, &error));
        QVERIFY(error.contains("empreinte"));
        // A truncated file is rejected before anything reads past its end.
        QFile f(dest);
        QVERIFY(f.open(QIODevice::ReadWrite));
        f.resize(f.size() - 10);
        f.close();
        QVERIFY(!read(dest, &error));
    }
    void updateMetadataKeepsPayload() {
        const QString dest = dir_.filePath("meta.cfclip");
        QVERIFY(write(payload(), {{"game", "Fortnite"}}, dest));
        const auto before = read(dest);
        QString error;
        QVERIFY2(updateMetadata(dest, {{"game", "Rocket League"}, {"payload", "forged"}}, &error),
                 qPrintable(error));
        const auto after = read(dest);
        QVERIFY(after.has_value());
        QCOMPARE(after->metadata["game"].toString(), QString("Rocket League"));
        QCOMPARE(after->metadata["payload"], before->metadata["payload"]);
        QCOMPARE(after->payloadSize, before->payloadSize);
        QVERIFY(after->metadataOffset > before->metadataOffset);
        QVERIFY(verify(dest));
    }
    void payloadDevice() {
        const QString src = payload(123457);
        const QString dest = dir_.filePath("device.cfclip");
        QVERIFY(write(src, {}, dest));
        QFile original(src);
        QVERIFY(original.open(QIODevice::ReadOnly));
        const QByteArray expected = original.readAll();
        PayloadDevice d(dest);
        QVERIFY(d.open(QIODevice::ReadOnly));
        QCOMPARE(d.size(), qint64(expected.size()));
        QCOMPARE(d.readAll(), expected); // stops at the payload end: the metadata is not part of it
        QVERIFY(d.seek(100000));
        QCOMPARE(d.read(16), expected.mid(100000, 16));
        QVERIFY(!d.seek(expected.size() + 1));
        PayloadDevice broken(src); // a plain .mkv is not an archive
        QVERIFY(!broken.open(QIODevice::ReadOnly));
        QVERIFY(!broken.errorText().isEmpty());
    }
    void extract() {
        const QString src = payload(50000);
        const QString dest = dir_.filePath("x.cfclip");
        QVERIFY(write(src, {}, dest));
        QVERIFY(extractPayload(dest, dir_.filePath("x.mkv")));
        QFile a(src), b(dir_.filePath("x.mkv"));
        QVERIFY(a.open(QIODevice::ReadOnly) && b.open(QIODevice::ReadOnly));
        QCOMPARE(a.readAll(), b.readAll());
    }
    void ffmpegInput() {
        QCOMPARE(inputArguments("C:/Clips/a.mp4"), (QStringList{"-i", "C:/Clips/a.mp4"}));
        const QString dest = dir_.filePath("in.cfclip");
        QVERIFY(write(payload(), {}, dest));
        QCOMPARE(inputArguments(dest), (QStringList{"-f", "matroska", "-skip_initial_bytes",
                                                    QString::number(kHeaderSize), "-i", dest}));
        QVERIFY(inputArguments(dir_.filePath("missing.cfclip")).isEmpty());
    }
    void encoderChoice() {
        const QString list = " V....D libx264              libx264 H.264\n"
                             " V....D hevc_amf             AMD AMF HEVC encoder (codec hevc)\n"
                             " V....D libsvtav1            SVT-AV1 encoder (codec av1)\n"
                             " A....D libopus              libopus Opus (codec opus)\n";
        const QStringList names = availableEncoders(list);
        QCOMPARE(names, (QStringList{"libx264", "hevc_amf", "libsvtav1", "libopus"}));
        // RX 6600: no AV1 hardware encoder, so AV1 runs on the processor and HEVC on the graphics card.
        QCOMPARE(pickEncoder("av1", names), QString("libsvtav1"));
        QCOMPARE(pickEncoder("hevc", names), QString("hevc_amf"));
        QCOMPARE(pickEncoder("av1", QStringList{"av1_nvenc", "libsvtav1"}), QString("av1_nvenc"));
        QVERIFY(pickEncoder("av1", QStringList{"libx264"}).isEmpty());
        QVERIFY(isHardwareEncoder("hevc_amf") && !isHardwareEncoder("libsvtav1"));
        QCOMPARE(usableCandidates("av1", QStringList{"libsvtav1", "av1_nvenc", "libx264"}),
                 (QStringList{"av1_nvenc", "libsvtav1"}));
        QVERIFY(
            encoderTestArguments("av1_amf").join(' ').contains("-c:v av1_amf -pix_fmt yuv420p -f null -"));
    }
    void packAndExportArguments() {
        PackOptions o;
        o.frameRate = 30;
        const auto a = packArguments({"-i", "in.mp4"}, "out.mkv", o, "libsvtav1", true);
        QVERIFY(a.join(' ').contains("-c:v libsvtav1 -crf 34 -preset 8"));
        QVERIFY(a.join(' ').contains("-g 150")); // 5 s at 30 fps
        QVERIFY(a.join(' ').contains("-map 0:a? "));
        QVERIFY(a.join(' ').contains("-c:a libopus -b:a 128k"));
        QCOMPARE(a.mid(a.size() - 3), (QStringList{"-f", "matroska", "out.mkv"}));
        const auto amf = packArguments({"-i", "in.mp4"}, "out.mkv", o, "hevc_amf", false).join(' ');
        QVERIFY(amf.contains("-rc cqp -qp_i 26 -qp_p 26"));
        QVERIFY(amf.contains("-c:a copy"));
        const auto mp4 = mp4Arguments({"-i", "in.cfclip"}, "out.mp4").join(' ');
        QVERIFY(mp4.contains("-c:v libx264 -crf 18"));
        QVERIFY(mp4.contains("-movflags +faststart -f mp4 out.mp4"));
        QVERIFY(mp4Arguments({"-i", "a"}, "b.mp4", -1).join(' ').contains("-c copy"));
    }
    // End to end with the real FFmpeg when it is installed: pack a generated clip, read it back, export MP4.
    void withFfmpeg() {
        const QString ffmpeg = QStandardPaths::findExecutable("ffmpeg");
        const QString ffprobe = QStandardPaths::findExecutable("ffprobe");
        if (ffmpeg.isEmpty() || ffprobe.isEmpty())
            QSKIP("FFmpeg absent");
        QProcess p;
        p.start(ffmpeg, {"-hide_banner", "-encoders"});
        p.waitForFinished(30000);
        const QStringList available = availableEncoders(QString::fromUtf8(p.readAllStandardOutput()));
        // Software only: CI machines list GPU encoders but have no GPU to run them.
        QString encoder;
        for (const auto *software : {"libsvtav1", "libaom-av1", "libx265"})
            if (encoder.isEmpty() && available.contains(software))
                encoder = software;
        if (encoder.isEmpty())
            QSKIP("no software AV1/HEVC encoder in this FFmpeg");
        const QString source = dir_.filePath("src.mp4"), mkv = dir_.filePath("src.mkv");
        QCOMPARE(QProcess::execute(ffmpeg, {"-v", "error", "-y", "-f", "lavfi", "-i",
                                            "testsrc2=s=320x180:r=30:d=3", "-f", "lavfi", "-i", "sine=d=3",
                                            "-c:v", "libx264", "-c:a", "aac", "-shortest", source}),
                 0);
        PackOptions o;
        o.frameRate = 30;
        o.preset = encoder == "libsvtav1" ? 12 : encoder == "libaom-av1" ? 8 : -1;
        const auto args =
            packArguments(inputArguments(source), mkv, o, encoder, available.contains("libopus"));
        QCOMPARE(QProcess::execute(ffmpeg, args), 0);
        const QString archive = dir_.filePath("src.cfclip");
        QString error;
        QVERIFY2(write(mkv, {{"game", "Test"}}, archive, &error), qPrintable(error));
        QVERIFY(verify(archive));
        QStringList in = inputArguments(archive);
        in.removeAll("-i");
        QProcess probe;
        probe.start(ffprobe,
                    QStringList{"-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0"} + in);
        probe.waitForFinished(30000);
        QVERIFY(qAbs(probe.readAllStandardOutput().trimmed().toDouble() - 3.0) < 0.1);
        const QString mp4 = dir_.filePath("back.mp4");
        QCOMPARE(QProcess::execute(ffmpeg, mp4Arguments(inputArguments(archive), mp4)), 0);
        QVERIFY(QFileInfo(mp4).size() > 0);
        // The editor's export reads the archive too: two passages cut from the .cfclip.
        cf::EditProject edit;
        edit.source = archive;
        edit.segments = {{0.2, 1.0, 1}, {1.5, 2.5, 2}};
        cf::ExportOptions eo;
        eo.fps = 30;
        const QString cut = dir_.filePath("cut.mp4");
        QCOMPARE(QProcess::execute(ffmpeg, cf::MediaJobs::exportArguments(edit, cut, eo)), 0);
        probe.start(ffprobe, {"-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", cut});
        probe.waitForFinished(30000);
        QVERIFY(qAbs(probe.readAllStandardOutput().trimmed().toDouble() - 1.3) < 0.1);
    }
};
QTEST_GUILESS_MAIN(ArchiveTests)
#include "ArchiveTests.moc"

// Automatic subtitles: sound cut in parts, words read from the engine, lines, model download. The engine itself
// runs when CLIPFORGE_TEST_SPEECH_MODEL (model file) and CLIPFORGE_TEST_SPEECH (a French video or sound) are given.
#include "speech/SpeechAudio.h"
#include "speech/SpeechModel.h"
#include "speech/Transcriber.h"
#include <QCryptographicHash>
#include <QDir>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>
#include <windows.h>
using namespace cf;
namespace {
// Serves one file, with or without byte ranges, and can hang up in the middle.
class FileServer : public QTcpServer {
  public:
    QByteArray body;
    bool ranges = true;
    int hangUpAfter = -1, status = 200;
    QList<QByteArray> asked; // Range headers received
    FileServer() {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            auto s = nextPendingConnection();
            connect(s, &QTcpSocket::readyRead, s, [this, s] {
                static const QRegularExpression range("Range: bytes=(\\d+)-", QRegularExpression::CaseInsensitiveOption);
                const auto m = range.match(QString::fromLatin1(s->readAll()));
                asked << m.captured(1).toLatin1();
                const qsizetype from = ranges && m.hasMatch() ? m.captured(1).toInt() : 0;
                QByteArray part = status == 200 ? body.mid(from) : QByteArray("Not Found");
                const int code = status == 200 && from ? 206 : status;
                s->write("HTTP/1.1 " + QByteArray::number(code) + " X\r\nContent-Length: " + QByteArray::number(part.size()) +
                         "\r\nConnection: close\r\n\r\n");
                s->write(hangUpAfter >= 0 ? part.left(hangUpAfter) : part);
                s->disconnectFromHost();
            });
        });
    }
    SpeechModel::Source source() const {
        return {QString("http://127.0.0.1:%1/model.bin").arg(serverPort()),
                QCryptographicHash::hash(body, QCryptographicHash::Sha256).toHex(), body.size()};
    }
};
QVector<SpokenWord> say(const QStringList &words, double each = 0.3) {
    QVector<SpokenWord> out;
    for (const auto &w : words)
        out << SpokenWord{w, out.size() * each, out.size() * each + each * 0.8};
    return out;
}
} // namespace
class SpeechTests : public QObject {
    Q_OBJECT
  private slots:
    void wordsAreReadFromTheEngine() {
        SpeechOutput o({{"part0.wav", 10.0}, {"part1.wav", 30.5}});
        for (const QString line : {
                 "Processing file: part0.wav", "Segments (1):", "Segment 0: [208 -> 736] \"ignored t0= 1 t1= 2\"",
                 "  [ 0] id= 1 frame= 0 dur_idx= 1 dur_val= 1 p=1.0 plog=0.0 t0=   0 t1=   0 word_start=false \"<|fr|>\"",
                 "  [ 1] id= 1 frame= 0 dur_idx= 1 dur_val= 1 p=1.0 plog=0.0 t0= 208 t1= 216 word_start=true \"▁g\"",
                 "  [ 2] id= 1 frame= 0 dur_idx= 1 dur_val= 1 p=1.0 plog=0.0 t0= 216 t1= 272 word_start=false \"auche\"",
                 "  [ 3] id= 1 frame= 0 dur_idx= 1 dur_val= 1 p=1.0 plog=0.0 t0= 272 t1= 400 word_start=false \".\"",
                 "  [ 4] id= 1 frame= 0 dur_idx= 1 dur_val= 1 p=1.0 plog=0.0 t0= 410 t1= 420 word_start=true \"▁dit\"",
                 "  [ 5] id= 1 frame= 0 dur_idx= 1 dur_val= 1 p=1.0 plog=0.0 t0= 420 t1= 430 word_start=true \"▁\"\"",
                 "Processing file: part1.wav", "Segments (1):",
                 "  [ 0] id= 1 frame= 0 dur_idx= 1 dur_val= 1 p=1.0 plog=0.0 t0=  50 t1= 100 word_start=false \"été\""})
            o.read(line);
        QCOMPARE(o.filesDone(), 2);
        QCOMPARE(o.words.size(), 3);
        QCOMPARE(o.words[0].text, "gauche.");
        QCOMPARE(o.words[0].from, 12.08);
        QCOMPARE(o.words[0].to, 12.72);
        QCOMPARE(o.words[1].text, "dit\"");
        QCOMPARE(o.words[2].text, "été"); // a new part always starts a word
        QCOMPARE(o.words[2].from, 31.0);
    }
    void subtitlesAreShortAndEven() {
        const auto words = say(QString("Franchement on aurait dû perdre cette manche mais il a raté son dernier tir. Bien joué !")
                                   .replace(" !", "!").split(' '));
        Caption look;
        look.style = 2;
        const auto lines = subtitlesOf(words, look);
        QStringList all;
        for (qsizetype i = 0; i < lines.size(); ++i) {
            all << lines[i].text;
            QVERIFY2(lines[i].text.size() <= 34, qPrintable(lines[i].text));
            QVERIFY(lines[i].spoken && lines[i].style == 2 && lines[i].to > lines[i].from);
            if (i)
                QVERIFY(lines[i].from >= lines[i - 1].to);
        }
        QCOMPARE(all.join(' '), "Franchement on aurait dû perdre cette manche mais il a raté son dernier tir. Bien joué!");
        QCOMPARE(all.last(), "Bien joué!");
        for (qsizetype i = 0; i + 1 < all.size(); ++i)
            QVERIFY2(all[i].size() >= 15, qPrintable(all[i]));
    }
    void subtitlesFollowPauses() {
        const auto lines = subtitlesOf({{"Attends", 1, 1.4}, {"viens", 4, 4.1}, {"vite", 4.2, 4.3}}, {});
        QCOMPARE(lines.size(), 2);
        QCOMPARE(lines[0].to, 1.75);
        QCOMPARE(lines[1].text, "viens vite");
        QVERIFY(lines[1].to - lines[1].from >= 0.69);
        QVERIFY(subtitlesOf({}, {}).isEmpty());
        QCOMPARE(subtitlesOf({{QString(80, 'a'), 0, 1}}, {}).size(), 1); // a word is never cut
    }
    void soundIsCutInPauses() {
        QTemporaryDir dir;
        QByteArray raw;
        const auto add = [&](double seconds, double level) {
            for (int i = 0; i < int(seconds * kSpeechRate); ++i) {
                const auto s = qint16(level * std::sin(i * 0.2));
                raw.append(reinterpret_cast<const char *>(&s), 2);
            }
        };
        add(20, 9000), add(0.5, 0), add(20, 9000), add(40, 0), add(3, 9000);
        QFile f(dir.filePath("s.raw"));
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(raw) == raw.size());
        f.close();
        const auto parts = cutSpeech(f.fileName(), dir.path());
        QVERIFY(parts.size() >= 3);
        QCOMPARE(parts[0].start, 0.0);
        QVERIFY2(parts[1].start > 20.05 && parts[1].start < 20.45, qPrintable(QString::number(parts[1].start)));
        double heard = 0;
        for (const auto &p : parts) {
            QFile wav(dir.filePath(p.name));
            QVERIFY(wav.open(QIODevice::ReadOnly));
            QCOMPARE(wav.read(4), "RIFF");
            QVERIFY(wav.size() - 44 <= 28 * kSpeechRate * 2);
            heard += double(wav.size() - 44) / 2 / kSpeechRate;
        }
        QVERIFY2(heard < 80, qPrintable(QString::number(heard))); // of 83.5 s: silence is left out
        QVERIFY(cutSpeech(dir.filePath("missing"), dir.path()).isEmpty());
    }
    void modelIsDownloadedAndResumed() {
        QTemporaryDir dir;
        FileServer server;
        for (int i = 0; i < 300000; ++i)
            server.body += char(i * 7 + i / 251);
        SpeechModel model(dir.path() + "/speech", server.source());
        QSignalSpy ready(&model, &SpeechModel::ready), failed(&model, &SpeechModel::failed);
        server.hangUpAfter = 100000;
        model.download();
        QVERIFY(model.downloading());
        QVERIFY(failed.wait(5000));
        QVERIFY(!model.installed());
        QCOMPARE(QFileInfo(model.folder() + "/parakeet-ultra.bin.part").size(), 100000);
        server.hangUpAfter = -1;
        model.download();
        QVERIFY(ready.wait(5000));
        QCOMPARE(server.asked.last(), "100000");
        QVERIFY(model.installed() && !model.downloading() && !model.checking());
        QFile f(model.folder() + "/" + SpeechModel::kFile);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), server.body);
        f.close();
        QVERIFY(model.remove());
        QVERIFY(!model.installed());
        // A server without ranges sends everything again.
        QFile part(model.folder() + "/parakeet-ultra.bin.part");
        QVERIFY(part.open(QIODevice::WriteOnly) && part.write("garbage") == 7);
        part.close();
        server.ranges = false;
        model.download();
        QVERIFY(ready.wait(5000));
        QVERIFY(model.installed());
    }
    void damagedOrMissingModelIsRefused() {
        QTemporaryDir dir;
        FileServer server;
        server.body = QByteArray(50000, 'x');
        auto source = server.source();
        source.sha256 = QString(64, '0');
        SpeechModel model(dir.path(), source);
        QSignalSpy failed(&model, &SpeechModel::failed);
        model.download();
        QVERIFY(failed.wait(5000));
        QVERIFY(!model.installed());
        QVERIFY(!QFile::exists(dir.filePath("parakeet-ultra.bin.part")));
        server.status = 404;
        model.download();
        QVERIFY(failed.wait(5000));
        QVERIFY(failed.last()[0].toString().contains("disponible"));
        QCOMPARE(QFileInfo(dir.filePath("parakeet-ultra.bin.part")).size(), 0); // not the error page
    }
    void frenchIsUnderstood() {
        const QString model = qEnvironmentVariable("CLIPFORGE_TEST_SPEECH_MODEL"), voice = qEnvironmentVariable("CLIPFORGE_TEST_SPEECH");
        if (model.isEmpty() || voice.isEmpty())
            QSKIP("Needs the speech model.");
        QTemporaryDir dir;
        const QString folder = dir.path() + "/été"; // user folders have accents
        QVERIFY(QDir().mkpath(folder));
        QVERIFY(CreateHardLinkW(LPCWSTR(QDir::toNativeSeparators(folder + "/parakeet-ultra.bin").utf16()),
                                LPCWSTR(QDir::toNativeSeparators(model).utf16()), nullptr));
        Transcriber t(QCoreApplication::applicationDirPath() + "/tools", folder);
        QSignalSpy finished(&t, &Transcriber::finished), failed(&t, &Transcriber::failed);
        bool gpu = false;
        connect(&t, &Transcriber::changed, &t, [&] { gpu |= t.onGpu(); });
        t.start({voice, {{0}}, 0, 19});
        QVERIFY(finished.wait(60000));
        qInfo() << "graphics card:" << gpu;
        const auto words = finished[0][0].value<QVector<SpokenWord>>();
        QStringList text;
        for (const auto &w : words)
            text << w.text;
        qInfo().noquote() << text.join(' ');
        QVERIFY(text.join(' ').contains("Couvre-moi, je recharge."));
        QVERIFY(!QDir(folder + "/work").exists());
        // Starting at 4 s: same times in the source.
        t.start({voice, {{0}}, 4, 19});
        QVERIFY(finished.wait(60000));
        const auto later = finished[1][0].value<QVector<SpokenWord>>();
        QVERIFY2(std::abs(later.last().from - words.last().from) < 0.2, qPrintable(QString::number(later.last().from)));
        t.start({voice, {{0}}, 0, 19});
        QTest::qWait(700);
        t.cancel();
        QVERIFY(!t.busy() && !QDir(folder + "/work").exists());
        QCOMPARE(finished.size(), 2);
        QCOMPARE(failed.size(), 0);
    }
};
QTEST_GUILESS_MAIN(SpeechTests)
#include "SpeechTests.moc"

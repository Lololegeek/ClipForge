// Kill detection: rules on made-up lines, then each source against a stand-in for the game.
#include "kills/KillBurst.h"
#include "settings/Settings.h"
#include "kills/KillFeed.h"
#include "kills/KillGames.h"
#include "kills/KillText.h"
#include "kills/KillWatcher.h"
#include "kills/PlayerName.h"
#include "kills/sources/GameStateConfig.h"
#include "kills/sources/GameStateSource.h"
#include "kills/sources/LeagueSource.h"
#include "kills/sources/MinecraftSource.h"
#include "kills/sources/ScreenReader.h"
#include "kills/sources/WarThunderSource.h"
#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>
namespace {
const QStringList kMe{"Zephyr"};
QStringList words(const char *line) {
    return QString::fromUtf8(line).split(' ', Qt::SkipEmptyParts);
}
// Answers GET requests with the JSON set for the start of the path; nothing set: 404.
class FakeGame : public QTcpServer {
  public:
    QHash<QString, QByteArray> pages;
    FakeGame() {
        connect(this, &QTcpServer::newConnection, this, [this] {
            auto *s = nextPendingConnection();
            connect(s, &QTcpSocket::readyRead, this, [this, s] {
                const QString path = QString::fromLatin1(s->readAll()).section(' ', 1, 1).section('?', 0, 0);
                const auto body = pages.value(path);
                s->write(QByteArray(body.isEmpty() ? "HTTP/1.1 404 Not Found" : "HTTP/1.1 200 OK") +
                         "\r\nConnection: close\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\n\r\n" + body);
                s->disconnectFromHost();
            });
        });
        listen(QHostAddress::LocalHost);
    }
    QString root() const {
        return QString("http://127.0.0.1:%1").arg(serverPort());
    }
};
QList<cf::TextWord> row(const char *line, double y) {
    QList<cf::TextWord> out;
    double x = 0;
    for (const auto &w : words(line)) {
        out << cf::TextWord{w, QRectF(x, y, w.size() * 8, 16)};
        x += w.size() * 8 + 10;
    }
    return out;
}
} // namespace
class KillTests : public QObject {
    Q_OBJECT
  private slots:
    void namesAreRecognised() {
        QCOMPARE(cf::playerNames(" Zephyr , Éclair#EUW,, x, Zephyr"), (QStringList{"Zephyr", "Éclair"}));
        QCOMPARE(cf::editDistance("kitten", "sitting"), 3);
        QCOMPARE(cf::editDistance("", "abc"), 3);
        QVERIFY(cf::isPlayer("Zephyr", kMe));
        QVERIFY(cf::isPlayer("[FR]Zephyr", kMe)); // clan tag
        QVERIFY(cf::isPlayer("Zephir", kMe));     // one letter misread
        QVERIFY(cf::isPlayer("C0l1n", {"Colin"}));
        QVERIFY(cf::isPlayer("eclair", {"Éclair"}));
        QVERIFY(!cf::isPlayer("Zebra", kMe));
        QVERIFY(!cf::isPlayer("Bod", {"Bob"})); // short names must be exact
        QVERIFY(!cf::isPlayer("", kMe));
    }
    void gamesAreRecognised() {
        QCOMPARE(cf::killGameOf(R"(C:\Riot Games\VALORANT\live\VALORANT-Win64-Shipping.exe)")->title, QString("Valorant"));
        QCOMPARE(cf::killGameOf("cs2.exe")->method, cf::KillMethod::GameState);
        QVERIFY(!cf::killGameOf("explorer.exe") && !cf::killGameOf(QString()));
        QSet<QString> all;
        for (const auto &g : cf::killGames())
            for (const auto &exe : g.executables) {
                QVERIFY2(exe == exe.toLower() && !all.contains(exe), qPrintable(exe));
                all << exe;
                QVERIFY((g.method == cf::KillMethod::Screen) == !g.feeds.isEmpty());
                QVERIFY(g.method != cf::KillMethod::Screen || g.needsName == g.banner.isEmpty());
            }
    }
    void theRightGameIsFollowed() {
        cf::KillWatcher watcher(false, nullptr);
        const QString pubg = R"(D:\Games\TslGame.exe)";
        watcher.look(pubg, {});
        QCOMPARE(watcher.game(), QString()); // off by default
        watcher.configure(true, {});
        watcher.look(pubg, {});
        QCOMPARE(watcher.game(), QString("PUBG"));
        watcher.look(pubg, "tf.exe"); // the clips show another window, which is closed
        QCOMPARE(watcher.game(), QString());
        watcher.look(pubg, {});
        watcher.look(R"(C:\Windows\explorer.exe)", {}); // the game is not open any more
        QCOMPARE(watcher.game(), QString());
        watcher.look("TslGame.exe", {});
        watcher.configure(false, {});
        QCOMPARE(watcher.game(), QString());
    }
    void feedLines_data() {
        QTest::addColumn<QString>("line");
        QTest::addColumn<QString>("victim"); // empty: not a kill of the player
        QTest::newRow("icon") << "Zephyr Kraken77" << "krakenvv";
        QTest::newRow("tag and noise") << "[FR] Zephyr — Kraken" << "kraken";
        QTest::newRow("sentence") << "Zephyr eliminated Kraken with Rifle (12 m)" << "kraken";
        QTest::newRow("french") << "Zephyr a éliminé Kraken avec Fusil" << "kraken";
        QTest::newRow("passive") << "Kraken éliminé par Zephyr" << "kraken";
        QTest::newRow("english passive") << "Kraken was eliminated by Zephyr" << "kraken";
        QTest::newRow("name in two words") << "Ze phyr Kraken" << "kraken";
        QTest::newRow("death") << "Kraken Zephyr" << "";
        QTest::newRow("passive death") << "Zephyr was eliminated by Kraken" << "";
        QTest::newRow("chat") << "Zephyr: bien joué" << "";
        QTest::newRow("chat apart") << "Zephyr : bien joué" << "";
        QTest::newRow("score") << "Zephyr 12 3 7" << "";
        QTest::newRow("others") << "Talon Kraken" << "";
        QTest::newRow("self") << "Zephyr Zephyr" << "";
    }
    void feedLines() {
        QFETCH(QString, line);
        QFETCH(QString, victim);
        const auto found = cf::KillFeed::victimInFeed(line.split(' '), kMe);
        QCOMPARE(found.has_value(), !victim.isEmpty());
        if (found && victim != "krakenvv") // the digits are kept: only the start is checked
            QCOMPARE(*found, cf::foldName(victim));
    }
    void bannerLines() {
        const auto kill = [](const char *line) { return cf::KillFeed::victimInBanner(words(line)).has_value(); };
        QVERIFY(kill("ELIMINATED Kraken"));
        QVERIFY(kill("Éliminé Kraken"));
        QVERIFY(kill("You killed Kraken with M416"));
        QVERIFY(kill("Vous avez tué Kraken"));
        QVERIFY(!kill("Eliminated by Kraken"));
        QVERIFY(!kill("Vous avez été éliminé par Kraken"));
        QVERIFY(!kill("Talon eliminated Kraken"));
        QVERIFY(!kill("ELIMINATED 3"));
        QVERIFY(!kill("Zone closing"));
    }
    void aLineCountsOnce() {
        cf::KillFeed feed;
        feed.setNames(kMe);
        const auto one = row("Zephyr Kraken", 10), moved = row("Zephyr Krakan", 44), two = row("Zephyr Mirage", 10);
        QCOMPARE(feed.read({one}, {}, 1000), QList<qint64>{}); // to be confirmed
        QCOMPARE(feed.read({one}, row("ELIMINATED Kraken", 5), 1700), QList<qint64>{1000});
        QCOMPARE(feed.read({moved + two}, {}, 2400), QList<qint64>{}); // it moved down, misread
        QCOMPARE(feed.read({moved + two}, {}, 3100), QList<qint64>{2400});
        QCOMPARE(feed.read({}, {}, 3800), QList<qint64>{});
        QCOMPARE(feed.read({one}, {}, 20000), QList<qint64>{}); // the same player, later
        QCOMPARE(feed.read({one}, {}, 20700), QList<qint64>{20000});
        // A line seen in one scan only is a misreading.
        QCOMPARE(feed.read({row("Zephyr Bandit", 10)}, {}, 40000), QList<qint64>{});
        QCOMPARE(feed.read({}, {}, 40700), QList<qint64>{});
    }
    void linesFollowThePicture() {
        auto mixed = row("Zephyr Kraken", 10) + row("Talon Mirage", 40);
        std::reverse(mixed.begin(), mixed.end());
        QCOMPARE(cf::KillFeed::lines(mixed), (QList<QStringList>{{"Zephyr", "Kraken"}, {"Talon", "Mirage"}}));
        QVERIFY(cf::KillFeed::lines({}).isEmpty());
    }
    void realPictures() {
        // Pictures made by tests/data/make_feeds.py, read by Windows' own text recognition.
        const QDir data(QFINDTESTDATA("data"));
        if (!cf::TextReader().available())
            QSKIP("Windows has no text recognition language here");
        if (!data.exists("feed_kill.png"))
            QSKIP("tests/data is not here");
        const QImage kill(data.filePath("feed_kill.png")), death(data.filePath("feed_death.png")), banner(data.filePath("banner_kill.png"));
        QVERIFY(!kill.isNull() && !death.isNull() && !banner.isNull());
        cf::ScreenReader reader;
        QSignalSpy kills(&reader, &cf::ScreenReader::killed), done(&reader, &cf::ScreenReader::done);
        reader.reset(kMe);
        reader.read({kill}, false, 1000);
        QCOMPARE(kills.count(), 0);
        reader.read({kill}, false, 1700);
        QCOMPARE(kills.count(), 1); // Zephyr > Kraken77, and not Talon > Zephyr
        QCOMPARE(kills[0][0].toLongLong(), 1000);
        reader.read({death}, false, 2400); // the same line, one row lower
        reader.read({death}, false, 3100);
        QCOMPARE(kills.count(), 1);
        reader.reset({"Mirage"}); // only ever killed
        reader.read({kill}, false, 1000);
        reader.read({kill}, false, 1700);
        QCOMPARE(kills.count(), 1);
        reader.reset({}); // without a name the banner is enough
        reader.read({banner}, true, 1000);
        reader.read({banner}, true, 1700);
        QCOMPARE(kills.count(), 2);
        QCOMPARE(done.count(), 8);
    }
    void minecraftLines() {
        QCOMPARE(cf::minecraftUser("[12:00:00] [Render thread/INFO]: Setting user: Zephyr"), QString("Zephyr"));
        const auto kill = [](const char *text) {
            return cf::minecraftKill(QString("[12:00:00] [Render thread/INFO]: [System] [CHAT] ") + QString::fromUtf8(text), kMe);
        };
        QVERIFY(kill("Kraken was slain by Zephyr"));
        QVERIFY(kill("Kraken was slain by Zephyr using [Excalibur]"));
        QVERIFY(kill("Kraken a été tué par Zephyr"));
        QVERIFY(kill("§cKraken §7was shot by §aZephyr§7."));
        QVERIFY(kill("Kraken walked into fire whilst fighting Zephyr"));
        QVERIFY(kill("Kraken fell off a ladder whilst trying to escape Zephyr"));
        QVERIFY(!kill("Zephyr was slain by Kraken"));
        QVERIFY(!kill("Zephyr was blown up by Zephyr"));
        QVERIFY(!kill("<Kraken> I was slain by Zephyr"));
        QVERIFY(!kill("[VIP] Kraken: I was slain by Zephyr"));
        QVERIFY(!kill("Zephyr joined the game"));
        QVERIFY(!cf::minecraftKill("[12:00:00] [Server thread/INFO]: Kraken was slain by Zephyr", kMe));
    }
    void warThunderLines() {
        QVERIFY(cf::warThunderKill("Zephyr (Spitfire) shot down Kraken (Bf 109)", kMe));
        QVERIFY(cf::warThunderKill("=ACE= Zephyr (M4A1) destroyed Kraken (Tiger H1)", kMe));
        QVERIFY(cf::warThunderKill("Zephyr (M4A1) a détruit Kraken (Tiger H1)", kMe));
        QVERIFY(!cf::warThunderKill("Zephyr (Spitfire) set afire Kraken (Bf 109)", kMe));
        QVERIFY(!cf::warThunderKill("Kraken (Bf 109) shot down Zephyr (Spitfire)", kMe));
        QVERIFY(!cf::warThunderKill("Zephyr (Spitfire) has crashed.", kMe));
    }
    void whiteNamesOnStrips() {
        // Valorant's feed: white names on turquoise and red strips, over a bright scene.
        const QDir data(QFINDTESTDATA("data"));
        if (!cf::TextReader().available() || !data.exists("feed_strips.png"))
            QSKIP("no text recognition language, or no tests/data");
        const QImage feed(data.filePath("feed_strips.png"));
        cf::ScreenReader reader;
        QSignalSpy kills(&reader, &cf::ScreenReader::killed);
        reader.reset(kMe, true);
        for (int scan = 0; scan < 7; ++scan) // as long as a line stays
            reader.read({feed}, false, 1000 + scan * 700);
        QCOMPARE(kills.count(), 3); // the kill of a team-mate and the player's own death do not count
    }
    void shortReplayKeepsASeries() {
        cf::Settings s;
        s.replaySeconds = 10;
        s.killBefore = 10;
        s.killAfter = 5;
        QCOMPARE(s.bufferSeconds(), 10);
        s.killAutoClip = true;
        QCOMPARE(s.bufferSeconds(), 35);
        s.replaySeconds = 60;
        QCOMPARE(s.bufferSeconds(), 60);
        s.replaySeconds = 10;
        cf::KillBurst burst;
        burst.setRules({1, s.killBefore, s.killAfter, s.bufferSeconds(), 2});
        for (const qint64 at : {100000, 104000, 107500})
            burst.add(at);
        QVERIFY(!burst.take(114000));
        const auto clip = burst.take(114500);
        QVERIFY(clip);
        QCOMPARE(clip->kills, 3);
        QCOMPARE(clip->seconds, 24.5);
    }
    void closeKillsMakeOneClip() {
        cf::KillBurst burst;
        burst.setRules({1, 10, 6, 60});
        QVERIFY(!burst.take(0));
        burst.add(100000);
        burst.add(104000);
        QVERIFY(!burst.take(109999));
        const auto clip = burst.take(110000);
        QVERIFY(clip);
        QCOMPARE(clip->kills, 2);
        QCOMPARE(clip->seconds, 20.0); // 10 s before the first one, up to now
        QVERIFY(!burst.pending());
        // Kills without a pause: taken while the first one is still in the replay.
        for (int i = 0; i <= 50; i += 5)
            burst.add(200000 + i * 1000);
        QVERIFY(!burst.take(249999));
        QCOMPARE(burst.take(250000)->seconds, 60.0);
        // Not enough kills: no clip, and the next burst starts from nothing.
        burst.setRules({3, 10, 6, 60});
        burst.add(300000);
        QVERIFY(!burst.take(310000));
        QVERIFY(!burst.pending());
    }
    void leagueOfLegends() {
        FakeGame game;
        const auto event = [](int id, const char *killer) {
            return QString(R"({"EventID":%1,"EventName":"ChampionKill","KillerName":"%2","VictimName":"Kraken"})").arg(id).arg(killer);
        };
        const auto events = [&](const QStringList &list) {
            game.pages["/liveclientdata/eventdata"] = "{\"Events\":[" + list.join(',').toUtf8() + "]}";
        };
        game.pages["/liveclientdata/activeplayer"] = R"({"riotId":"Zephyr#EUW"})";
        game.pages["/liveclientdata/playerlist"] = R"([{"riotId":"Zephyr#EUW","championName":"Rumble"},{"riotId":"Kraken#EUW","championName":"Annie"}])";
        events({event(0, "Zephyr")}); // before ClipForge listened
        cf::LeagueSource source(nullptr, game.root());
        QSignalSpy kills(&source, &cf::KillSource::killed);
        source.start();
        QTest::qWait(500);
        QCOMPARE(kills.count(), 0);
        events({event(0, "Zephyr"), event(1, "Zephyr"), event(2, "Kraken"), event(3, "Rumble")}); // 3: streamer mode
        QTRY_COMPARE_WITH_TIMEOUT(kills.count(), 2, 3000);
        QTest::qWait(1200);
        QCOMPARE(kills.count(), 2);
        source.stop();
        events({event(4, "Zephyr")});
        QTest::qWait(1200);
        QCOMPARE(kills.count(), 2);
    }
    void warThunder() {
        FakeGame game;
        game.pages["/hudmsg"] = R"json({"events":[],"damage":[{"id":7,"msg":"Zephyr (A) destroyed Talon (B)"}]})json";
        cf::WarThunderSource source(nullptr, game.root());
        source.setNames(kMe);
        QSignalSpy kills(&source, &cf::KillSource::killed);
        source.start();
        QTest::qWait(500);
        QCOMPARE(kills.count(), 0);
        game.pages["/hudmsg"] = R"json({"events":[],"damage":[{"id":8,"msg":"Zephyr (A) destroyed Kraken (B)"},{"id":9,"msg":"Kraken (B) has crashed."}]})json";
        QTRY_COMPARE_WITH_TIMEOUT(kills.count(), 1, 3000);
        QTest::qWait(1200);
        QCOMPARE(kills.count(), 1);
    }
    void minecraft() {
        QTemporaryDir dir;
        const QString log = dir.filePath("latest.log"), chat = "[12:00:00] [Render thread/INFO]: [CHAT] ";
        const auto write = [&](const QString &text, QIODevice::OpenMode mode = QIODevice::Append) {
            QFile f(log);
            QVERIFY(f.open(QIODevice::WriteOnly | mode));
            f.write(text.toUtf8());
        };
        write("[12:00:00] [main/INFO]: Setting user: Zephyr\n" + chat + "Talon was slain by Zephyr\n");
        cf::MinecraftSource source(nullptr, {log});
        QSignalSpy kills(&source, &cf::KillSource::killed);
        source.start();
        QTest::qWait(700);
        QCOMPARE(kills.count(), 0); // said before ClipForge listened
        write(chat + "Kraken a été tué par Zeph");
        QTest::qWait(700);
        QCOMPARE(kills.count(), 0); // half a line
        write("yr\n" + chat + "Zephyr was slain by Kraken\n");
        QTRY_COMPARE_WITH_TIMEOUT(kills.count(), 1, 2000);
        write("[13:00:00] [main/INFO]: Setting user: Talon\n", QIODevice::Truncate); // the game restarts, another account
        QTest::qWait(700);
        write(chat + "Kraken was slain by Talon\n");
        QTRY_COMPARE_WITH_TIMEOUT(kills.count(), 2, 2000);
    }
    void gameStateCounts() {
        cf::GameStateCounter counter;
        const auto state = [&](const char *json) {
            const auto doc = QJsonDocument::fromJson(json);
            Q_ASSERT(doc.isObject());
            return counter.read(doc.object());
        };
        const char *me2 = R"({"provider":{"steamid":"1"},"map":{"name":"de_dust2"},"player":{"steamid":"1","activity":"playing","match_stats":{"kills":2}}})";
        const char *me4 = R"({"provider":{"steamid":"1"},"map":{"name":"de_dust2"},"player":{"steamid":"1","activity":"playing","match_stats":{"kills":4}}})";
        const char *mate = R"({"provider":{"steamid":"1"},"map":{"name":"de_dust2"},"player":{"steamid":"2","activity":"playing","match_stats":{"kills":20}}})";
        QCOMPARE(state(me2), 0); // joined with 2 kills already
        QCOMPARE(state(mate), 0);
        QCOMPARE(state(me4), 2);
        QCOMPARE(state(me4), 0);
        QCOMPARE(state(me2), 0); // new match on the same map
        QCOMPARE(state(R"({"provider":{"steamid":"1"},"player":{"steamid":"1","activity":"menu"}})"), 0);
        QCOMPARE(state(me4), 0);
        QCOMPARE(state(R"({"map":{"matchid":"9"},"player":{"steamid":"1","kills":0}})"), 0); // Dota 2
        QCOMPARE(state(R"({"map":{"matchid":"9"},"player":{"steamid":"1","kills":1}})"), 1);
    }
    void gameStateIsReceived() {
        cf::GameStateSource source(nullptr, "secret", 0);
        QSignalSpy kills(&source, &cf::KillSource::killed);
        source.start();
        QVERIFY(source.port());
        QTcpSocket game;
        game.connectToHost(QHostAddress::LocalHost, source.port());
        QVERIFY(game.waitForConnected(2000));
        const auto post = [&](int count, const char *token) {
            const QByteArray body = QString(R"({"auth":{"token":"%1"},"map":{"name":"m"},"player":{"match_stats":{"kills":%2}}})").arg(token).arg(count).toUtf8();
            return "POST / HTTP/1.1\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\n\r\n" + body;
        };
        const QByteArray both = post(0, "secret") + post(1, "secret"); // one connection, cut anywhere
        game.write(both.left(70));
        game.flush();
        QTest::qWait(100);
        game.write(both.mid(70));
        QTRY_COMPARE_WITH_TIMEOUT(kills.count(), 1, 2000);
        game.write(post(3, "wrong"));
        QTest::qWait(200);
        QCOMPARE(kills.count(), 1);
        QVERIFY(game.readAll().startsWith("HTTP/1.1 200 OK"));
    }
    void gameStateFiles() {
        QCOMPARE(cf::gamestate::parseLibraries("\"0\" { \"path\"\t\t\"D:\\\\Steam Library\" } \"1\" { \"path\" \"E:\\\\S\" }"),
                 (QStringList{"D:/Steam Library", "E:/S"}));
        QTemporaryDir dir;
        const QString cs = dir.filePath("steamapps/common/Counter-Strike Global Offensive/game/csgo/cfg");
        QVERIFY(QDir().mkpath(cs));
        const QString file = cs + "/gamestate_integration_clipforge.cfg";
        const QString token = cf::gamestate::install({dir.path()});
        QCOMPARE(token.size(), 32);
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains(token.toLatin1()));
        f.close();
        QCOMPARE(cf::gamestate::install({dir.path()}), token); // the same one next time
        QVERIFY(!QDir(dir.filePath("steamapps/common/dota 2 beta")).exists()); // not installed: nothing written
        cf::gamestate::remove({dir.path()});
        QVERIFY(!QFile::exists(file) && QDir(cs).exists());
    }
};
QTEST_GUILESS_MAIN(KillTests)
#include "KillTests.moc"

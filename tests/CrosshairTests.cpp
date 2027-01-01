// The crosshair: its drawing pixel by pixel, its file, its codes, when it shows, and its real window on
// Windows.
#include "crosshair/CrosshairCaution.h"
#include "crosshair/CrosshairChoice.h"
#include "crosshair/CrosshairStore.h"
#include "crosshair/design/CrosshairCode.h"
#include "crosshair/design/CrosshairImage.h"
#include "crosshair/design/CrosshairPainter.h"
#include "crosshair/design/CrosshairPresets.h"
#include "crosshair/overlay/CrosshairOverlay.h"
#include "hotkeys/GlobalHotkeys.h"
#include <QBuffer>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QSet>
#include <QTemporaryDir>
#include <QtTest>
#ifdef Q_OS_WIN
#include <windows.h>
#endif
using namespace cf;
using L = CrosshairLayer;
namespace {
CrosshairDesign one(const L &layer) {
    return {"mine", "Test", {layer}};
}
// Pixel of the crosshair, from the corner shared by the four pixels of the middle.
QColor at(const QImage &picture, int x, int y) {
    const QPoint p(picture.width() / 2 + x, picture.height() / 2 + y);
    return picture.valid(p) ? picture.pixelColor(p) : QColor(0, 0, 0, 0);
}
int drawn(const QImage &picture) {
    int count = 0;
    for (int y = 0; y < picture.height(); ++y)
        for (int x = 0; x < picture.width(); ++x)
            count += picture.pixelColor(x, y).alpha() > 0;
    return count;
}
QByteArray png(int width, int height, QColor color = Qt::red) {
    QImage image(width, height, QImage::Format_ARGB32);
    image.fill(color);
    QByteArray bytes;
    QBuffer out(&bytes);
    out.open(QIODevice::WriteOnly);
    image.save(&out, "PNG");
    return bytes;
}
const QString kGame = "c:\\jeux\\exemple.exe", kValorant = "C:\\Riot Games\\VALORANT-Win64-Shipping.exe";
FrontWindow front(const QString &executable, bool game = true) {
    return {executable, QRect(0, 0, 1920, 1080), true, game};
}
#ifdef Q_OS_WIN
constexpr wchar_t kStandIn[] = L"CrosshairStandIn";
QColor pixel(int x, int y) {
    HDC screen = GetDC(nullptr);
    const COLORREF c = GetPixel(screen, x, y);
    ReleaseDC(nullptr, screen);
    return QColor(GetRValue(c), GetGValue(c), GetBValue(c));
}
// This program again, as a borderless game: one plain colour over the whole screen.
int standIn() {
    WNDCLASSW c{};
    c.lpfnWndProc = [](HWND h, UINT message, WPARAM w, LPARAM l) -> LRESULT {
        return DefWindowProcW(h, message, w, l);
    };
    c.hInstance = GetModuleHandleW(nullptr);
    c.hbrBackground = CreateSolidBrush(RGB(20, 90, 40));
    c.lpszClassName = kStandIn;
    RegisterClassW(&c);
    CreateWindowExW(0, kStandIn, L"Stand-in", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN),
                    GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, c.hInstance, nullptr);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0)
        DispatchMessageW(&m);
    return 0;
}
#endif
} // namespace
class CrosshairTests : public QObject {
    Q_OBJECT
  private slots:
    void crossIsExact() {
        L l;
        l.size = 8, l.thickness = 2, l.gap = 4, l.outline = 0;
        const auto p = paintCrosshair(one(l));
        QCOMPARE(p.width() % 2, 0);
        QCOMPARE(drawn(p), 4 * 8 * 2);
        for (int s : {-1, 0}) { // the two pixels of the thickness
            QCOMPARE(at(p, s, -5), l.color);
            QCOMPARE(at(p, s, 4), l.color);
            QCOMPARE(at(p, -12, s), l.color);
            QCOMPARE(at(p, 11, s), l.color);
        }
        QCOMPARE(at(p, 0, -4).alpha(), 0);
        QCOMPARE(at(p, 0, 3).alpha(), 0);
        QCOMPARE(at(p, 0, 12).alpha(), 0);
        QCOMPARE(at(p, 1, 4).alpha(), 0);
    }
    void oddThicknessKeepsEvenGaps() {
        L l;
        l.size = 5, l.thickness = 3, l.gap = 2, l.outline = 0;
        const auto p = paintCrosshair(one(l));
        QCOMPARE(drawn(p), 4 * 5 * 3);
        // The middle is the pixel (0, 0): two empty pixels on each side of it.
        for (int d : {-2, -1, 0, 1, 2})
            QCOMPARE(at(p, d, 0).alpha(), 0);
        QCOMPARE(at(p, -3, 0), l.color);
        QCOMPARE(at(p, 3, 0), l.color);
        QCOMPARE(at(p, 0, -3), l.color);
        QCOMPARE(at(p, 0, 3), l.color);
    }
    void outlineGoesAround() {
        L l;
        l.shape = L::Dot, l.size = 2, l.outline = 1, l.outlineColor = Qt::blue;
        const auto p = paintCrosshair(one(l));
        QCOMPARE(drawn(p), 16);
        QCOMPARE(at(p, -1, -1), l.color);
        QCOMPARE(at(p, -2, -2), QColor(Qt::blue));
        QCOMPARE(at(p, 1, 0), QColor(Qt::blue));
    }
    void opacityHidesTheOutlineBelow() {
        L l;
        l.shape = L::Dot, l.size = 2, l.outline = 2, l.color = Qt::white, l.opacity = 0.5;
        const auto c = at(paintCrosshair(one(l)), 0, 0);
        QVERIFY(qAbs(c.alpha() - 128) <= 2);
        QVERIFY(c.red() > 250); // not greyed by the black outline
    }
    void armsAndRotation() {
        L l;
        l.size = 6, l.gap = 3, l.outline = 0, l.up = false;
        auto p = paintCrosshair(one(l));
        QCOMPARE(at(p, 0, -5).alpha(), 0);
        QCOMPARE(at(p, 0, 4), l.color);
        l.rotation = 90; // the missing arm is now on the right, still pixel by pixel
        p = paintCrosshair(one(l));
        QCOMPARE(drawn(p), 3 * 6 * 2);
        QCOMPARE(at(p, 4, 0).alpha(), 0);
        QCOMPARE(at(p, 0, -5), l.color);
    }
    void roundShapes() {
        L l;
        l.shape = L::Circle, l.size = 30, l.thickness = 2, l.gap = 0, l.outline = 0;
        auto p = paintCrosshair(one(l));
        QCOMPARE(at(p, 0, 0).alpha(), 0);
        QVERIFY(at(p, 13, 0).alpha() > 200 && at(p, -14, 0).alpha() > 200 && at(p, 0, 13).alpha() > 200);
        QCOMPARE(at(p, 16, 0).alpha(), 0);
        l.gap = 40; // open on the diagonals
        p = paintCrosshair(one(l));
        QVERIFY(at(p, 13, 0).alpha() > 200);
        QCOMPARE(at(p, 10, 10).alpha(), 0);
        l.right = false;
        QCOMPARE(at(paintCrosshair(one(l)), 13, 0).alpha(), 0);
        l = L();
        l.shape = L::Square, l.size = 20, l.thickness = 2, l.gap = 10, l.outline = 0;
        p = paintCrosshair(one(l));
        QCOMPARE(at(p, -10, -10), l.color);
        QCOMPARE(at(p, 0, -10).alpha(), 0);
        QCOMPARE(at(p, 9, 9), l.color);
        l = L();
        l.shape = L::Chevron, l.size = 20, l.thickness = 3, l.gap = 0, l.outline = 0;
        p = paintCrosshair(one(l));
        QCOMPARE(at(p, 0, -2).alpha(), 0); // nothing above the point aimed at
        QVERIFY(at(p, 0, 2).alpha() > 0);
        QCOMPARE(at(p, 0, 8).alpha(), 0);
    }
    void nothingToDraw() {
        QVERIFY(paintCrosshair({}).isNull());
        L l;
        l.up = l.right = l.down = l.left = false;
        QVERIFY(paintCrosshair(one(l)).isNull());
        l = L();
        l.shape = L::Image;
        QVERIFY(paintCrosshair(one(l)).isNull());
    }
    void picture() {
        L l;
        l.shape = L::Image, l.size = 10, l.image = png(10, 6);
        const auto p = paintCrosshair(one(l));
        QCOMPARE(drawn(p), 60);
        QCOMPARE(at(p, 0, 0), QColor(Qt::red));
        QCOMPARE(at(p, 0, 3).alpha(), 0);
    }
    void picturesAreChecked() {
        QVERIFY(!checkedCrosshairImage(png(128, 128)).isEmpty());
        QVERIFY(checkedCrosshairImage(png(129, 10)).isEmpty());
        QVERIFY(checkedCrosshairImage("not a picture").isEmpty());
        QVERIFY(checkedCrosshairImage({}).isEmpty());
        QTemporaryDir dir;
        QFile f(dir.filePath("big.png"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(png(600, 300));
        f.close();
        QString error;
        const auto small = importCrosshairImage(f.fileName(), &error);
        QCOMPARE(QImage::fromData(small.png).size(), QSize(128, 64));
        QCOMPARE(small.size, 200);
        QVERIFY(importCrosshairImage(dir.filePath("absent.png"), &error).png.isEmpty());
        QVERIFY(error.startsWith("absent.png"));
    }
    void transparentPicture() {
        // A whole screen with a small crosshair in the middle, half transparent, longer below than above.
        QTemporaryDir dir;
        const QString file = dir.filePath("ecran.png");
        QImage screen(1920, 1080, QImage::Format_ARGB32);
        screen.fill(Qt::transparent);
        const QColor ink(255, 0, 0, 128);
        for (int y = 540 - 4; y < 540 + 10; ++y)
            for (int x : {959, 960})
                screen.setPixelColor(x, y, ink);
        QVERIFY(screen.save(file));
        QString error;
        const auto read = importCrosshairImage(file, &error);
        QCOMPARE(QImage::fromData(read.png).size(), QSize(2, 20)); // as much above as below
        QCOMPARE(read.size, 2);
        L l;
        l.shape = L::Image, l.size = read.size, l.image = read.png;
        auto p = paintCrosshair(one(l));
        QCOMPARE(drawn(p), 2 * 14);
        QCOMPARE(at(p, 0, 0).alpha(), 128);
        QCOMPARE(at(p, 0, 0).red(), 255);
        QCOMPARE(at(p, -1, -4).alpha(), 128);
        QCOMPARE(at(p, 0, -5).alpha(), 0);
        QCOMPARE(at(p, 0, 9).alpha(), 128);
        QCOMPARE(at(p, 0, 10).alpha(), 0);
        l.size *= 3; // enlarged without blur
        p = paintCrosshair(one(l));
        QCOMPARE(drawn(p), 9 * 2 * 14);
        const auto back = crosshairFromCode(crosshairCode(one(l)));
        QVERIFY(back && back->layers.first().image == l.image);
        screen.fill(Qt::transparent);
        QVERIFY(screen.save(file));
        QVERIFY(importCrosshairImage(file, &error).png.isEmpty());
        QVERIFY(error.contains("transparente"));
        // No transparency: kept whole, whatever its name says.
        QImage photo(20, 10, QImage::Format_RGB32);
        photo.fill(Qt::green);
        QVERIFY(photo.save(file, "BMP"));
        QCOMPARE(importCrosshairImage(file, &error).size, 20);
    }
    void presets() {
        QSet<QString> ids, names;
        for (const auto &d : crosshairPresets()) {
            QVERIFY2(isCrosshairPreset(d.id) && !ids.contains(d.id) && !names.contains(d.name),
                     qPrintable(d.id));
            ids << d.id;
            names << d.name;
            const auto p = paintCrosshair(d);
            QVERIFY2(!p.isNull() && p.width() <= 200, qPrintable(d.id));
            QVERIFY2(CrosshairDesign::fromJson(d.json()) == d, qPrintable(d.id));
        }
        QVERIFY(ids.contains(CrosshairPrefs().current));
        QVERIFY(ids.size() >= 20);
    }
    void wrongValuesAreRepaired() {
        const auto l = L::fromJson({{"shape", "cube"},
                                    {"size", 99999},
                                    {"thickness", -4},
                                    {"gap", "wide"},
                                    {"opacity", 12},
                                    {"color", "red; drop"},
                                    {"rotation", 1e300},
                                    {"x", -1e9},
                                    {"up", 3}});
        const L d;
        QCOMPARE(l.shape, L::Cross);
        QCOMPARE(l.size, 200);
        QCOMPARE(l.thickness, 1);
        QCOMPARE(l.gap, d.gap);
        QCOMPARE(l.opacity, 1.0);
        QCOMPARE(l.color, d.color);
        QCOMPARE(l.rotation, 359);
        QCOMPARE(l.x, -200);
        QVERIFY(l.up);
        QJsonArray many;
        for (int i = 0; i < 50; ++i)
            many << QJsonObject{{"shape", "dot"}};
        QCOMPARE(CrosshairDesign::fromJson({{"layers", many}}).layers.size(), CrosshairDesign::kMaxLayers);
    }
    void codes() {
        for (auto d : crosshairPresets()) {
            const auto code = crosshairCode(d);
            QVERIFY2(code.size() < 1900, qPrintable(d.id)); // fits in a Discord message
            const auto back = crosshairFromCode(" `" + code + "`\n");
            QVERIFY(back.has_value());
            QVERIFY(back->id.isEmpty());
            d.id.clear();
            QVERIFY(*back == d);
        }
        const auto code = crosshairCode(crosshairPresets().first());
        for (const QString &bad : {QString(), QString("CFV1-"), QString("bonjour"), "CFV2-" + code.mid(5),
                                   code.left(30), code + "é", QString("CFV1-e30")})
            QVERIFY2(!crosshairFromCode(bad), qPrintable(bad));
    }
    void storeKeepsEverything() {
        QTemporaryDir dir;
        const QString file = dir.filePath("sub/crosshairs.json");
        QString id;
        {
            CrosshairStore s(file);
            QCOMPARE(s.current().id, CrosshairPrefs().current);
            auto copy = *s.find("std-cercle");
            copy.name = "Le mien";
            id = s.put(copy); // a preset is copied, never changed
            QVERIFY(!id.isEmpty() && !isCrosshairPreset(id));
            QCOMPARE(s.find("std-cercle")->name, QString("Cercle"));
            s.prefs.current = id;
            s.prefs.enabled = true;
            s.prefs.hotkey = hotkey::make(0x78, hotkey::kCtrl);
            s.prefs.games[kGame] = {"Exemple", id, 3, -4};
            QVERIFY(s.save());
        }
        CrosshairStore s(file);
        QCOMPARE(s.current().name, QString("Le mien"));
        QVERIFY(s.prefs.enabled);
        QCOMPARE(s.prefs.hotkey, hotkey::make(0x78, hotkey::kCtrl));
        QCOMPARE(s.prefs.games[kGame], (CrosshairGame{"Exemple", id, 3, -4}));
        auto changed = s.current();
        changed.layers.first().size = 50;
        QCOMPARE(s.put(changed), id);
        QCOMPARE(s.designs().size(), 1);
        QVERIFY(!s.remove("std-cercle"));
        QVERIFY(s.remove(id));
        QCOMPARE(s.prefs.current, CrosshairPrefs().current);
        QVERIFY(s.prefs.games[kGame].design.isEmpty());
    }
    void damagedFileIsSetAside() {
        QTemporaryDir dir;
        const QString file = dir.filePath("crosshairs.json");
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{\"enabled\": tr");
        f.close();
        CrosshairStore s(file);
        QVERIFY(!s.prefs.enabled && s.designs().isEmpty());
        QVERIFY(QFile::exists(file + ".bad"));
        QVERIFY(s.save());
        const auto p = CrosshairPrefs::fromJson({{"enabled", true}, {"hotkey", 65}, {"x", 5}, {"y", "a"}});
        QVERIFY(p.enabled);
        QCOMPARE(p.hotkey, 0); // a letter alone would be taken from every game
        QCOMPARE(p.x, 5);
        QCOMPARE(p.y, 0);
    }
    void choice() {
        using enum CrosshairChoice::Why;
        CrosshairPrefs p;
        QCOMPARE(chooseCrosshair(p, front(kGame)).why, Off);
        p.enabled = true;
        p.x = 2;
        auto c = chooseCrosshair(p, front(kGame));
        QCOMPARE(c.why, Shown);
        QCOMPARE(c.design, p.current);
        QCOMPARE(c.centre, QPoint(962, 540));
        QCOMPARE(chooseCrosshair(p, front(kGame, false)).why, NoGame);
        QCOMPARE(chooseCrosshair(p, {}).why, NoGame);
        // A game added by hand counts even when nothing tells it is one, on any screen, with its own offset.
        p.games[kGame] = {"Exemple", "std-point", 0, 10};
        c = chooseCrosshair(p, {"C:\\Jeux\\Exemple.exe", QRect(-1600, 100, 1600, 900), false, false});
        QCOMPARE(c.why, Shown);
        QCOMPARE(c.design, QString("std-point"));
        QCOMPARE(c.centre, QPoint(-800, 560));
        p.games[kGame].design = CrosshairGame::kNone;
        QCOMPARE(chooseCrosshair(p, front(kGame)).why, OffHere);
    }
    void publishersRules() {
        using enum CrosshairChoice::Why;
        CrosshairPrefs p;
        p.enabled = true;
        QCOMPARE(chooseCrosshair(p, front(kValorant)).why, Unclear);
        p.games[kValorant.toLower()] = {"Valorant", "", 0, 0};
        QCOMPARE(chooseCrosshair(p, front(kValorant)).why, Unclear);
        p.games[kValorant.toLower()].design = "std-point";
        QCOMPARE(chooseCrosshair(p, front(kValorant)).why, Shown);
        for (const QString &exe :
             {QString("D:/steamapps/common/The Finals/Discovery.exe"), QString("d:\\ea\\bf6.exe")}) {
            p.games[exe.toLower()] = {"", "std-point", 0, 0}; // no setting goes around the publisher
            QCOMPARE(chooseCrosshair(p, front(exe)).why, Forbidden);
            QVERIFY(!crosshairCaution(exe).text.isEmpty());
        }
        QCOMPARE(crosshairCaution(kGame).level, CrosshairCaution::None);
    }
#ifdef Q_OS_WIN
    // The real window, on the real screen.
    void windowOverTheScreen() {
        const HWND before = GetForegroundWindow();
        CrosshairWindow w;
        QVERIFY(!w.isOpen());
        L l;
        l.shape = L::Square, l.size = 40, l.thickness = 20, l.gap = 0, l.outline = 0,
        l.color = QColor(255, 0, 200);
        const QPoint centre(300, 300);
        QVERIFY(w.show(paintCrosshair(one(l)), centre));
        const HWND h = w.handle();
        const auto style = GetWindowLongPtrW(h, GWL_EXSTYLE);
        for (LONG_PTR flag : std::initializer_list<LONG_PTR>{WS_EX_LAYERED, WS_EX_TRANSPARENT, WS_EX_TOPMOST,
                                                             WS_EX_NOACTIVATE, WS_EX_TOOLWINDOW})
            QVERIFY(style & flag);
        QVERIFY(IsWindowVisible(h));
        QCOMPARE(GetForegroundWindow(), before);                 // the game keeps the keyboard
        QVERIFY(WindowFromPoint({centre.x(), centre.y()}) != h); // and the clicks
        DWORD affinity = 1;
        QVERIFY(GetWindowDisplayAffinity(h, &affinity));
        QCOMPARE(affinity, DWORD(WDA_NONE)); // never hidden from captures
        RECT r{};
        GetWindowRect(h, &r);
        QCOMPARE(QPoint((r.left + r.right) / 2, (r.top + r.bottom) / 2), centre);
        QTRY_COMPARE(pixel(centre.x(), centre.y()), l.color);
        QCOMPARE(pixel(centre.x() - 20, centre.y() - 20), l.color);
        QVERIFY(pixel(centre.x() + 20, centre.y() + 20) != l.color);
        w.setVeiled(true);
        QVERIFY(!IsWindowVisible(h));
        w.setVeiled(false);
        QVERIFY(IsWindowVisible(h));
        w.close();
        QVERIFY(!IsWindow(h) && !w.isOpen());
    }
    // From end to end: another program fills the screen like a borderless game, and the crosshair follows it.
    void followsTheGameInFront() {
        QTemporaryDir dir;
        CrosshairStore store(dir.filePath("crosshairs.json"));
        auto d = one(L::fromJson({{"shape", "square"},
                                  {"size", 30},
                                  {"thickness", 15},
                                  {"gap", 0},
                                  {"outline", 0},
                                  {"color", "#ff00c8"}}));
        store.prefs.current = store.put(d);
        store.prefs.enabled = true;
        store.prefs.x = 40;
        QProcess game;
        game.start(QCoreApplication::applicationFilePath(), {"--stand-in"});
        QVERIFY(game.waitForStarted());
        const auto end = qScopeGuard([&] {
            game.kill();
            game.waitForFinished();
        });
        HWND window = nullptr;
        QTRY_VERIFY((window = FindWindowW(kStandIn, nullptr)) != nullptr);
        for (int i = 0; i < 20 && GetForegroundWindow() != window; ++i) {
            SetForegroundWindow(window);
            QTest::qWait(100);
        }
        if (GetForegroundWindow() != window)
            QSKIP("Windows keeps another program in front");
        const auto seen = frontWindow();
        QVERIFY(seen.fullscreen);
        QVERIFY(seen.executable.endsWith("crosshair_tests.exe", Qt::CaseInsensitive));
        const QPoint centre(GetSystemMetrics(SM_CXSCREEN) / 2 + 40, GetSystemMetrics(SM_CYSCREEN) / 2);
        const QColor ink("#ff00c8"), floor(20, 90, 40);
        QTRY_COMPARE(pixel(centre.x(), centre.y()), floor);
        CrosshairOverlay overlay(store, [](const FrontWindow &f) { return f.fullscreen; });
        QSignalSpy changes(&overlay, &CrosshairOverlay::stateChanged);
        overlay.refresh();
        QCOMPARE(overlay.state(), CrosshairChoice::Shown);
        QTRY_COMPARE(pixel(centre.x(), centre.y()), ink);
        QCOMPARE(GetForegroundWindow(), window);
        QCOMPARE(WindowFromPoint({centre.x(), centre.y()}), window); // the click goes to the game
        store.prefs.games[seen.executable.toLower()] = {"Jeu", CrosshairGame::kNone, 0, 0};
        overlay.refresh();
        QCOMPARE(overlay.state(), CrosshairChoice::OffHere);
        QTRY_COMPARE(pixel(centre.x(), centre.y()), floor);
        store.prefs.games.clear();
        overlay.refresh();
        QTRY_COMPARE(pixel(centre.x(), centre.y()), ink);
        ShowWindow(window, SW_MINIMIZE); // by itself, without a refresh
        QTRY_VERIFY(!FindWindowW(L"ClipForgeCrosshair", nullptr));
        QVERIFY(changes.count() >= 3);
    }
#endif
};
int main(int argc, char **argv) {
#ifdef Q_OS_WIN
    if (argc > 1 && !qstrcmp(argv[1], "--stand-in"))
        return standIn();
#endif
    QGuiApplication app(argc, argv);
    CrosshairTests tests;
    return QTest::qExec(&tests, argc, argv);
}
#include "CrosshairTests.moc"

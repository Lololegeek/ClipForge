#include "CaptionItem.h"
#include "Controller.h"
#include "CrosshairController.h"
#include "CrosshairGames.h"
#include "CrosshairItem.h"
#include "UiScript.h"
#include "WindowFrame.h"
#include "platform/FileAssociation.h"
#include "platform/LaunchRequest.h"
#include "playback/PlaybackAudio.h"
#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QIcon>
#include <QCryptographicHash>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QMessageBox>
#include <QMutex>
#include <QMutexLocker>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>
#include <QVideoSink>
#include <QVideoFrame>
#include <chrono>
#include <memory>
#include <cstdarg>
#include <thread>
#include <objbase.h>
#include <shobjidl_core.h>
#include <windows.h>
namespace {
QFile logfile;
QMutex logMutex;
void writeLog(QString s) {
    QMutexLocker lock(&logMutex);
    if (logfile.isOpen()) {
        logfile.write((QDateTime::currentDateTime().toString(Qt::ISODateWithMs) + " " + s + "\n").toUtf8());
        logfile.flush();
    }
}
void obsLog(int level, const char *format, va_list args, void *) {
    if (level > LOG_INFO)
        return;
    char text[8192];
    vsnprintf(text, sizeof(text), format, args);
    writeLog(QString::fromUtf8(text));
}
} // namespace
int main(int argc, char **argv) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    SetCurrentProcessExplicitAppUserModelID(L"ClipForge.Desktop");
    QApplication app(argc, argv);
    app.setFont(QFont("Segoe UI", 10));
    app.setApplicationName("ClipForge");
    app.setOrganizationName("ClipForge");
    app.setApplicationVersion(CF_VERSION);
    app.setDesktopFileName("ClipForge");
    app.setWindowIcon(QIcon(":/assets/ClipForge.ico"));
    app.setQuitOnLastWindowClosed(false);
    QQuickStyle::setStyle("Basic");
    qmlRegisterType<cf::PlaybackAudio>("ClipForge.Playback", 1, 0, "PlaybackAudio");
    qmlRegisterType<cf::CaptionItem>("ClipForge.Playback", 1, 0, "CaptionItem");
    qmlRegisterType<cf::CrosshairItem>("ClipForge.Playback", 1, 0, "CrosshairItem");
    const auto args = app.arguments();
    bool test = args.contains("--self-test");
    // Explorer: "ClipForge.exe <clip>" (double-click) or "ClipForge.exe --export-mp4 <clip>" (right-click).
    const cf::LaunchRequest launch = test ? cf::LaunchRequest{} : cf::parseLaunch(args);
    auto argument = [&](QString key, QString fallback) {
        int i = args.indexOf(key);
        return i >= 0 && i + 1 < args.size() ? args[i + 1] : fallback;
    };
    QString data =
        argument("--data-dir", QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    QDir().mkpath(data);
    cf::installCrashHandler(data);
    QLockFile lock(data + "/instance.lock");
    const QString pipe = "ClipForge-" + QCryptographicHash::hash(QDir::cleanPath(data).toUtf8(), QCryptographicHash::Sha1).toHex().left(16);
    if (!lock.tryLock(0)) {
        // Another instance owns the data directory: hand it the request (show its window, open or export a
        // clip) instead of exiting silently.
        for (int i = 0; i < 10; ++i) {
            QLocalSocket socket;
            socket.connectToServer(pipe);
            if (socket.waitForConnected(500)) {
                // Explorer gave this process the right to take the foreground: pass it on, or the running
                // ClipForge would only flash in the taskbar.
                AllowSetForegroundWindow(ASFW_ANY);
                socket.write(cf::encodeLaunch(launch));
                socket.waitForBytesWritten(1000);
                socket.disconnectFromServer();
                if (socket.state() != QLocalSocket::UnconnectedState)
                    socket.waitForDisconnected(1000);
                return 0;
            }
            QThread::msleep(300);
            if (lock.tryLock(0))
                break;
        }
        if (!lock.isLocked()) {
            QMessageBox::warning(nullptr, "ClipForge",
                                 "ClipForge est déjà en cours d'exécution ou n'a pas fini de se fermer.\n"
                                 "Patientez quelques secondes ou terminez ClipForge.exe dans le Gestionnaire des tâches.");
            return 2;
        }
    }
    // Quitting must always end the process: if OBS shutdown hangs, kill ourselves after a grace period.
    QObject::connect(&app, &QApplication::aboutToQuit, &app, [] {
        std::thread([] {
            std::this_thread::sleep_for(std::chrono::seconds(10));
            TerminateProcess(GetCurrentProcess(), 0);
        }).detach();
    });
    logfile.setFileName(data + "/clipforge.log");
    if (logfile.size() > 8 * 1024 * 1024) {
        QFile::remove(data + "/clipforge.previous.log");
        logfile.rename(data + "/clipforge.previous.log");
        logfile.setFileName(data + "/clipforge.log");
    }
    logfile.open(QIODevice::WriteOnly | QIODevice::Append);
    qInstallMessageHandler([](QtMsgType, const QMessageLogContext &, const QString &s) { writeLog(s); });
    base_set_log_handler(obsLog, nullptr);
    auto dir = QCoreApplication::applicationDirPath();
    QString runtime = argument("--obs-runtime", dir + "/obs");
    SetDllDirectoryW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(runtime + "/bin/64bit").utf16()));
    // OBS mux and GPU capability subprocesses resolve their helpers from the OBS binary directory.
    QDir::setCurrent(runtime + "/bin/64bit");
    int result = 0;
    {
        QProcess fixture;
        if (args.contains("--window-test")) {
            fixture.start(dir + "/ClipForgeFixture.exe");
            fixture.waitForStarted(5000);
            QThread::msleep(300);
        }
        cf::Controller controller(runtime, data, dir + "/tools", test);
        QLocalServer::removeServer(pipe);
        QLocalServer instanceServer;
        instanceServer.listen(pipe);
        QObject::connect(&instanceServer, &QLocalServer::newConnection, &controller, [&] {
            while (auto client = instanceServer.nextPendingConnection()) {
                // One request per line; ClipForge 1.2 and older send a bare "show" and close.
                auto handled = std::make_shared<bool>(false);
                auto readLines = [&controller, client, handled] {
                    while (client->canReadLine()) {
                        *handled = true;
                        controller.handleLaunch(cf::decodeLaunch(client->readLine(4096)));
                    }
                };
                auto finish = [&controller, client, handled, readLines] {
                    readLines();
                    const QByteArray rest = client->readAll();
                    if (!*handled || !rest.trimmed().isEmpty())
                        controller.handleLaunch(cf::decodeLaunch(rest.left(4096)));
                    *handled = true;
                    client->deleteLater();
                };
                QObject::connect(client, &QLocalSocket::readyRead, &controller, readLines);
                QObject::connect(client, &QLocalSocket::disconnected, &controller, finish);
                if (client->state() == QLocalSocket::UnconnectedState)
                    finish();
                else
                    readLines();
            }
        });
        const bool shown = !test && !args.contains("--ui-test") && !args.contains("--editor-test") &&
                           !args.contains("--screenshot") && !args.contains("--ui-script");
        cf::CrosshairController crosshairs(data, cf::crosshairGameTest(controller), shown);
        QObject::connect(&crosshairs, &cf::CrosshairController::noticed, &controller,
                         [&controller](const QString &text, bool error) { controller.notify(text, error); });
        cf::WindowFrame frame;
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("appController", &controller);
        engine.rootContext()->setContextProperty("windowFrame", &frame);
        engine.rootContext()->setContextProperty("crosshairs", &crosshairs);
        engine.rootContext()->setContextProperty("clipLibrary", controller.library());
        qInfo("Loading QML");
        engine.load(QUrl("qrc:/ui/App.qml"));
        qInfo("QML loaded");
        if (engine.rootObjects().isEmpty())
            return 3;
        if (!test)
            cf::PlaybackAudio::prepare();
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        window->setIcon(app.windowIcon());
        QObject::connect(&controller, &cf::Controller::showWindow, window, [window] {
            window->showNormal();
            window->raise();
            window->requestActivate();
        });
        if(args.contains("--offscreen-window")){window->setFlags(window->flags()|Qt::WindowDoesNotAcceptFocus);window->setProperty("_q_showWithoutActivating",true);window->setPosition(-8000,-8000);}
        frame.attach(window);
        // An export from Explorer runs in the background: the window opens only for "Ouvrir".
        if (test || args.contains("--headless") || launch.action == cf::LaunchRequest::ExportMp4)
            window->hide();
        else if (!controller.config()["startMinimized"].toBool())
            window->show();
        if (args.contains("--screenshot")) {
            if (qEnvironmentVariableIsSet("CF_PAGE"))
                window->setProperty("page", qEnvironmentVariableIntValue("CF_PAGE"));
            if (qEnvironmentVariableIsSet("CF_GAME_DIALOG"))
                QTimer::singleShot(1200, window, [window] {
                    if (auto d = window->findChild<QObject *>("gameDialog"))
                        QMetaObject::invokeMethod(d, "openFor", Q_ARG(QVariant, "c:\\games\\demo.exe"),
                                                  Q_ARG(QVariant, "Firefighting Simulator: Ignite"));
                });
            if (qEnvironmentVariableIsSet("CF_SLIDESHOW")) // play, recap or summary
                QTimer::singleShot(600, window, [window] {
                    QMetaObject::invokeMethod(window, "startSlideshow");
                    const QString step = qEnvironmentVariable("CF_SLIDESHOW");
                    auto show = window->findChild<QObject *>("slideshow");
                    if (show && step != "play")
                        QMetaObject::invokeMethod(show, "end");
                    if (show && step != "play" && step != "recap")
                        show->setProperty("statPage", show->property("slides").toList().size());
                    // image: saves the recap picture; video: exports the first three clips + recap, then quits.
                    if (show && (step == "image" || step == "video"))
                        QTimer::singleShot(800, show, [show, step] {
                            QMetaObject::invokeMethod(show, "exportRecap", Q_ARG(QVariant, step == "video"), Q_ARG(QVariant, 3));
                        });
                });
            if (qEnvironmentVariableIsSet("CF_UPDATE_DIALOG"))
                QTimer::singleShot(1200, window, [window] { QMetaObject::invokeMethod(window, "previewUpdate"); });
            QTimer::singleShot(2200, &app, [window, data] { window->grabWindow().save(data + "/ui.png"); });
            if (qEnvironmentVariable("CF_SLIDESHOW") == "video") {
                auto poll = new QTimer(&app);
                QObject::connect(poll, &QTimer::timeout, &app, [&controller, started = std::make_shared<bool>(false)] {
                    if (controller.slideshowBusy())
                        *started = true;
                    else if (*started)
                        QApplication::quit();
                });
                poll->start(500);
            } else {
                QTimer::singleShot(3000, &app, &QApplication::quit);
            }
        }
        if (args.contains("--ui-script") && !cf::playUiScript(window, argument("--ui-script", {}), data))
            qCritical("The interface script cannot be read");
        // Precise timers: a coarse one may be 5 % off, enough to skip the final check.
        if (args.contains("--ui-test")) {
            for (int page = 0; page < 6; ++page) {
                QTimer::singleShot(1200 + page * 4000, Qt::PreciseTimer, &app, [window, page, &controller] {
                    window->setProperty("page", page);
                    if (page == 3 && controller.library()->count() > 0) {
                        controller.selectClip(0);
                        if (auto audio = window->findChild<QObject *>("playbackAudio"))
                            audio->setProperty("volume", 0);
                        if (auto player = window->findChild<QObject *>("clipPlayer"))
                            QMetaObject::invokeMethod(player, "play");
                    }
                    if (page == 5) {
                        auto field = window->findChild<QObject *>("replaySecondsField");
                        if (field)
                            field->setProperty("text", "90");
                    }
                });
                QTimer::singleShot(4500 + page * 4000, Qt::PreciseTimer, &app, [window, data, page] {
                    window->grabWindow().save(data + QString("/page-%1.png").arg(page));
                });
            }
            QTimer::singleShot(25500, Qt::PreciseTimer, &app, [window, &app] {
                auto field = window->findChild<QObject *>("replaySecondsField");
                if (!field || field->property("text").toString() != "90") {
                    qCritical("UI validation failed: settings reset during metrics refresh");
                    app.exit(5);
                } else
                    qInfo("UI validation passed: edited settings survive metrics refresh");
            });
            QTimer::singleShot(26000, Qt::PreciseTimer, &app, &QApplication::quit);
        }
        if(args.contains("--editor-test")){
            QTimer::singleShot(1500, Qt::PreciseTimer, &app,[window,&controller]{if(controller.library()->count()>0)controller.selectClip(controller.library()->count()>1?1:0);window->setProperty("page",3);});
            QTimer::singleShot(2500, Qt::PreciseTimer, &app,[window]{if(auto audio=window->findChild<QObject*>("playbackAudio"))audio->setProperty("volume",0);if(auto player=window->findChild<QObject*>("clipPlayer"))QMetaObject::invokeMethod(player,"play");});
            QTimer::singleShot(9500, Qt::PreciseTimer, &app,[window,data,&app]{window->grabWindow().save(data+"/editor-playing.png");auto player=qobject_cast<QMediaPlayer*>(window->findChild<QObject*>("clipPlayer"));if(!player||player->position()<1000||!player->videoSink()||!player->videoSink()->videoFrame().isValid()){qCritical("Editor playback validation failed");app.exit(6);}else qInfo("Editor playback validation passed: actual video frame and advancing position");});
            QTimer::singleShot(11000, Qt::PreciseTimer, &app,&QApplication::quit);
        }
        const bool uiOnly =
            args.contains("--ui-test") || args.contains("--editor-test") || args.contains("--screenshot") ||
            args.contains("--ui-script");
        if (!test && !uiOnly) // the presentation of the new interface never covers a test
            window->setProperty("introAllowed", true);
        // Installed copies keep the .cfclip association pointing at this ClipForge.exe: an in-app update
        // replaces the files without running the installer that writes it. The portable ZIP stays unregistered.
        if (!test && !uiOnly && QFile::exists(dir + "/unins000.exe") &&
            !cf::association::isRegistered(QCoreApplication::applicationFilePath()))
            qInfo("cfclip association %s", cf::association::registerCfclip(QCoreApplication::applicationFilePath())
                                               ? "registered"
                                               : "could not be written");
        if (launch.action != cf::LaunchRequest::None)
            QTimer::singleShot(0, &controller, [&controller, launch] { controller.handleLaunch(launch); });
        result = app.exec();
        if (fixture.state() != QProcess::NotRunning) {
            fixture.kill();
            fixture.waitForFinished(3000);
        }
    }
    CoUninitialize();
    return result;
}

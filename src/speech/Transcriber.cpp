#include "Transcriber.h"
#include "SpeechAudio.h"
#include "SpeechModel.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QProcess>
#include <QThread>
#include <QThreadPool>
#include <algorithm>
#include <windows.h>
namespace cf {
namespace {
constexpr double kSoundReady = 0.06, kModelLoaded = 0.15;
}
Transcriber::Transcriber(QString tools, QString modelFolder, QObject *parent)
    : QObject(parent), tools_(std::move(tools)), folder_(std::move(modelFolder)) {}
Transcriber::~Transcriber() {
    end();
}
QString Transcriber::work() const {
    return folder_ + "/work";
}
void Transcriber::setProgress(double value) {
    progress_ = value;
    emit changed();
}
void Transcriber::start(const Request &request) {
    if (busy_ || request.tracks.isEmpty())
        return;
    request_ = request;
    busy_ = true;
    stopped_ = std::make_shared<std::atomic_bool>(false);
    listen();
}
QProcess *Transcriber::process(const QString &program, const QStringList &arguments) {
    auto p = new QProcess(this);
    process_ = p;
    p->setProgram(program);
    p->setArguments(arguments);
    p->setWorkingDirectory(work());
    // The Microsoft runtime is next to ClipForge.exe.
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert("PATH", QDir::toNativeSeparators(QCoreApplication::applicationDirPath()) + ";" + environment.value("PATH"));
    p->setProcessEnvironment(environment);
    p->setCreateProcessArgumentsModifier(
        [](QProcess::CreateProcessArguments *a) { a->flags |= BELOW_NORMAL_PRIORITY_CLASS | CREATE_NO_WINDOW; });
    connect(p, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            fail("un fichier de ClipForge manque. Réinstalle l'application.");
    });
    return p;
}
void Transcriber::listen() {
    QDir(work()).removeRecursively();
    if (!QDir().mkpath(work()))
        return fail("impossible d'écrire dans le dossier de ClipForge.");
    auto p = process(tools_ + "/ffmpeg.exe", speechAudioArguments(request_.source, request_.tracks.takeFirst(), request_.from,
                                                                 request_.to, work() + "/sound.raw"));
    connect(p, &QProcess::finished, this, [this, p](int code) {
        p->deleteLater();
        if (code) {
            qWarning().noquote() << "Subtitles, sound:" << p->readAllStandardError().right(600);
            return fail("le son de ce clip est illisible.");
        }
        cut();
    });
    p->start();
    setProgress(0);
}
void Transcriber::cut() {
    setProgress(kSoundReady);
    QThreadPool::globalInstance()->start([self = QPointer(this), stopped = stopped_, folder = work()] {
        const auto parts = cutSpeech(folder + "/sound.raw", folder, [&] { return stopped->load(); });
        QMetaObject::invokeMethod(
            qApp,
            [self, stopped, parts] {
                if (self && !stopped->load())
                    self->transcribe(parts);
            },
            Qt::QueuedConnection);
    });
}
void Transcriber::transcribe(const QVector<SpeechPart> &parts) {
    if (parts.isEmpty())
        return heard({});
    // Half the threads: hyper-threading brings nothing here, and a game or the video keeps the rest.
    const int threads = std::clamp(QThread::idealThreadCount() / 2, 1, 6);
    QStringList arguments{"-ps", "-t", QString::number(threads), "-m", QString("../") + SpeechModel::kFile};
    QHash<QString, double> starts;
    for (const auto &part : parts) {
        arguments << "-f" << part.name;
        starts.insert(part.name, request_.from + part.start);
    }
    auto p = process(tools_ + "/speech/parakeet-cli.exe", arguments);
    // The Vulkan module is kept apart: on the processor, a broken graphics driver is not even loaded.
    const QString gpu = tools_ + "/speech/gpu/ggml-vulkan.dll";
    const bool tryGpu = gpuAllowed_ && QFile::exists(gpu);
    if (tryGpu) {
        auto environment = p->processEnvironment();
        environment.insert("GGML_BACKEND_PATH", QDir::toNativeSeparators(gpu));
        p->setProcessEnvironment(environment);
    }
    p->setStandardOutputFile(QProcess::nullDevice()); // the text alone; the times are on the other output
    auto output = std::make_shared<SpeechOutput>(starts);
    auto tail = std::make_shared<QString>();
    const auto read = [this, p, output, tail, count = parts.size()] {
        while (p->canReadLine()) {
            const QString line = QString::fromUtf8(p->readLine()).trimmed();
            const int before = output->filesDone();
            output->read(line);
            if (line.startsWith("error:"))
                *tail += line + "\n";
            if (line.contains("using Vulkan")) {
                onGpu_ = true;
                qInfo().noquote() << "Subtitles:" << line;
            }
            if (line.startsWith("Successfully loaded") || output->filesDone() != before)
                setProgress(kModelLoaded + (1 - kModelLoaded) * output->filesDone() / double(count));
        }
    };
    p->setReadChannel(QProcess::StandardError);
    connect(p, &QProcess::readyReadStandardError, this, read);
    connect(p, &QProcess::finished, this, [this, p, output, tail, read, parts, tryGpu](int code) {
        read();
        p->deleteLater();
        if (code || output->filesDone() < parts.size()) {
            qWarning().noquote() << "Subtitles, engine: exit" << code << *tail;
            if (tryGpu) {
                gpuAllowed_ = onGpu_ = false;
                return transcribe(parts);
            }
            return fail("le moteur de reconnaissance s'est arrêté.");
        }
        heard(output->words);
    });
    p->start();
}
void Transcriber::heard(const QVector<SpokenWord> &words) {
    if (words.isEmpty() && !request_.tracks.isEmpty())
        return listen();
    end();
    emit changed();
    emit finished(words);
}
void Transcriber::end() {
    if (stopped_)
        *stopped_ = true;
    if (auto p = process_.data()) {
        process_.clear();
        p->disconnect(this);
        if (p->state() != QProcess::NotRunning) {
            p->kill();
            p->waitForFinished(3000);
        }
        p->deleteLater();
    }
    if (busy_)
        QDir(work()).removeRecursively();
    busy_ = onGpu_ = false;
    progress_ = 0;
}
void Transcriber::cancel() {
    if (!busy_)
        return;
    end();
    emit changed();
}
void Transcriber::fail(const QString &error) {
    end();
    emit changed();
    emit failed(error);
}
} // namespace cf

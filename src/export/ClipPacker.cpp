#include "ClipPacker.h"
#include "archive/ClipArchive.h"
#include "archive/Packing.h"
#include <QDir>
#include <QFileInfo>
#include <QMutexLocker>
#include <QStandardPaths>
namespace cf {
ClipPacker::ClipPacker(QString tools, QString tempDir, QObject *parent)
    : QObject(parent), tools_(std::move(tools)), temp_(std::move(tempDir)) {
    thread_ = QThread::create([this] { loop(); });
    thread_->start(QThread::LowPriority);
}

ClipPacker::~ClipPacker() {
    {
        QMutexLocker lock(&mutex_);
        stop_ = true;
        queue_.clear();
    }
    cancel_ = true; // kills a running FFmpeg; its half-written files are removed by the job
    wake_.wakeAll();
    thread_->wait();
    delete thread_;
}

QString ClipPacker::tool(const QString &name) const {
    const QString p = tools_ + "/" + name + ".exe";
    return QFileInfo::exists(p) ? p : QStandardPaths::findExecutable(name);
}

void ClipPacker::pack(const QString &mp4, const QString &game, bool highCompression) {
    const QFileInfo f(mp4);
    Job job;
    job.source = f.absoluteFilePath();
    job.destination = archive::archivePathFor(job.source);
    job.game = game;
    job.highCompression = highCompression;
    QMutexLocker lock(&mutex_);
    queue_.enqueue(job);
    wake_.wakeAll();
}

void ClipPacker::exportMp4(const QString &clip, const QString &destination) {
    Job job;
    job.pack = false;
    job.source = clip;
    job.destination = destination;
    QMutexLocker lock(&mutex_);
    queue_.prepend(job); // the user is waiting for an export, not for a background compression
    wake_.wakeAll();
}

bool ClipPacker::busyWith(const QString &path) const {
    const QString p = QFileInfo(path).absoluteFilePath();
    QMutexLocker lock(&mutex_);
    if (current_ == p)
        return true;
    for (const auto &j : queue_)
        if (j.source == p)
            return true;
    return false;
}

void ClipPacker::loop() {
    for (;;) {
        Job job;
        {
            QMutexLocker lock(&mutex_);
            while (!stop_ && queue_.isEmpty())
                wake_.wait(&mutex_);
            if (stop_)
                return;
            job = queue_.dequeue();
            current_ = job.source;
        }
        runJob(job);
        QMutexLocker lock(&mutex_);
        current_.clear();
    }
}

void ClipPacker::runJob(const Job &job) {
    const QString ffmpeg = tool("ffmpeg"), ffprobe = tool("ffprobe");
    if (!job.pack) {
        QString error;
        if (archive::exportMp4(ffmpeg, job.source, job.destination, &error, &cancel_))
            emit exported(job.source, job.destination);
        else if (!cancel_)
            emit exportFailed(job.source, "Export MP4 impossible : " + error);
        return;
    }
    if (job.highCompression && !probed_) {
        probed_ = true;
        QByteArray list;
        archive::runTool(ffmpeg, {"-hide_banner", "-encoders"}, &list);
        opus_ = archive::availableEncoders(QString::fromUtf8(list)).contains("libopus");
        av1_ = archive::findAv1Encoder(ffmpeg, job.source);
    }
    archive::PackRequest r;
    r.source = job.source;
    r.destination = job.destination;
    r.game = job.game;
    r.ffmpeg = ffmpeg;
    r.ffprobe = ffprobe;
    r.tempDir = temp_;
    r.highCompression = job.highCompression;
    r.av1Encoder = av1_;
    r.opus = opus_;
    // Half the processor: a game started during the encode keeps the other half.
    r.threads = std::max(1, QThread::idealThreadCount() / 2);
    const auto result = archive::packClip(r, &cancel_);
    if (cancel_)
        return;
    if (result.ok)
        emit packed(job.source, result.archive, result.before, result.after, result.note);
    else
        emit packFailed(job.source, result.error);
}
} // namespace cf

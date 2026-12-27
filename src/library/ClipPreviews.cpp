#include "ClipPreviews.h"
#include "archive/ClipArchive.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <windows.h>
namespace cf {
namespace {
constexpr int kFrameWidth = 320, kFrameHeight = 180, kQueue = 6, kKeptSheets = 600, kTimeoutMs = 30000;
} // namespace

ClipPreviews::ClipPreviews(QString tools, QString cache, QObject *parent)
    : QObject(parent), tools_(std::move(tools)), cache_(std::move(cache)) {
    QDir().mkpath(cache_);
    QTimer::singleShot(15000, this, [this] { prune(); });
}
ClipPreviews::~ClipPreviews() {
    if (process_) {
        process_->disconnect(this);
        process_->kill();
        process_->waitForFinished(2000);
    }
}
QString ClipPreviews::sheetFor(const QString &path) const {
    const QFileInfo f(path);
    const auto key = f.absoluteFilePath() + QString::number(f.size()) + QString::number(f.lastModified().toMSecsSinceEpoch());
    return cache_ + "/" + QCryptographicHash::hash(key.toUtf8(), QCryptographicHash::Sha1).toHex() + ".jpg";
}
QString ClipPreviews::strip(QString path, double duration) {
    if (duration <= 0 || !QFileInfo::exists(path))
        return {};
    const QString sheet = sheetFor(path);
    if (QFileInfo(sheet).size() > 0)
        return QUrl::fromLocalFile(sheet).toString();
    push({path, duration, false});
    return {};
}
QVariantList ClipPreviews::peaks(QString path) {
    const auto it = peaks_.constFind(path);
    if (it != peaks_.cend())
        return *it;
    if (QFileInfo::exists(path))
        push({path, 0, true});
    return {};
}
void ClipPreviews::push(const Job &job) {
    const QString key = job.path + (job.sound ? "|a" : "|v");
    if (failed_.contains(key) || (process_ && current_.path == job.path && current_.sound == job.sound))
        return;
    queue_.removeIf([&](const Job &j) { return j.path == job.path && j.sound == job.sound; });
    queue_.prepend(job);
    if (queue_.size() > kQueue)
        queue_.removeLast();
    next();
}
void ClipPreviews::next() {
    if (process_ || queue_.isEmpty())
        return;
    current_ = queue_.takeFirst();
    QStringList args{"-v", "error", "-nostdin", "-y", "-threads", "1"};
    if (!current_.sound)
        args << "-skip_frame" << "nokey"; // keyframes only: a 60 s clip costs a few dozen decoded pictures
    args << archive::inputArguments(current_.path);
    if (current_.sound) {
        args << "-map" << "0:a:0" << "-vn" << "-ac" << "1" << "-ar" << "4000" << "-f" << "s16le" << "pipe:1";
    } else {
        frames_ = std::make_unique<QTemporaryDir>();
        args << "-an" << "-sn" << "-vf"
             << QString("fps=%1/%2,scale=%3:%4:force_original_aspect_ratio=increase:flags=fast_bilinear,crop=%3:%4")
                    .arg(kFrames)
                    .arg(current_.duration, 0, 'f', 3)
                    .arg(kFrameWidth)
                    .arg(kFrameHeight)
             << "-frames:v" << QString::number(kFrames) << "-q:v" << "5" << frames_->filePath("%02d.jpg");
    }
    process_ = new QProcess(this);
    process_->setCreateProcessArgumentsModifier(
        [](QProcess::CreateProcessArguments *a) { a->flags |= BELOW_NORMAL_PRIORITY_CLASS | CREATE_NO_WINDOW; });
    connect(process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            finish(false);
    });
    connect(process_, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this](int code, QProcess::ExitStatus status) { finish(code == 0 && status == QProcess::NormalExit); });
    QTimer::singleShot(kTimeoutMs, process_, [p = process_] { p->kill(); });
    const QString own = tools_ + "/ffmpeg.exe";
    process_->start(QFileInfo::exists(own) ? own : QStandardPaths::findExecutable("ffmpeg"), args);
}
void ClipPreviews::finish(bool ok) {
    const Job job = current_;
    if (ok && job.sound) {
        const auto values = peaksOf(process_->readAllStandardOutput());
        if (peaks_.size() > 200)
            peaks_.clear();
        peaks_.insert(job.path, values);
        emit peaksReady(job.path, values);
    } else if (ok) {
        const QString sheet = sheetFor(job.path);
        ok = compose(sheet);
        if (ok)
            emit stripReady(job.path, QUrl::fromLocalFile(sheet).toString());
    }
    if (!ok)
        failed_.insert(job.path + (job.sound ? "|a" : "|v"));
    frames_.reset();
    process_->deleteLater();
    process_ = nullptr;
    next();
}
bool ClipPreviews::compose(const QString &sheet) const {
    // The bundled FFmpeg has no tile filter: the sheet is drawn here. A short clip gives fewer frames, the
    // last one then fills the remaining cells.
    QImage image(kFrameWidth * kColumns, kFrameHeight * kRows, QImage::Format_RGB32);
    image.fill(Qt::black);
    QPainter painter(&image);
    QImage frame;
    for (int i = 0; i < kFrames; ++i) {
        const QImage read(frames_->filePath(QString("%1.jpg").arg(i + 1, 2, 10, QChar('0'))));
        if (!read.isNull())
            frame = read;
        if (frame.isNull())
            return false;
        painter.drawImage(QPoint(i % kColumns * kFrameWidth, i / kColumns * kFrameHeight), frame);
    }
    painter.end();
    return image.save(sheet, "JPG", 82);
}
QVariantList ClipPreviews::peaksOf(const QByteArray &pcm16) {
    const qsizetype samples = pcm16.size() / 2;
    QVariantList out;
    if (samples < kPeaks)
        return out;
    QVector<double> values(kPeaks, 0);
    double top = 0;
    for (qsizetype i = 0; i < samples; ++i) {
        qint16 v;
        std::memcpy(&v, pcm16.constData() + i * 2, 2);
        double &slot = values[i * kPeaks / samples];
        slot = std::max(slot, std::abs(int(v)) / 32768.0);
        top = std::max(top, slot);
    }
    for (double v : values)
        out << (top > 0.001 ? std::sqrt(v / top) : 0.0); // square root: quiet passages stay readable
    return out;
}
void ClipPreviews::prune() const {
    const auto files = QDir(cache_).entryInfoList({"*.jpg"}, QDir::Files, QDir::Time); // newest first
    for (qsizetype i = kKeptSheets; i < files.size(); ++i)
        QFile::remove(files[i].absoluteFilePath());
}
} // namespace cf

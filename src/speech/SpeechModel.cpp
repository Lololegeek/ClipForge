#include "SpeechModel.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStorageInfo>
#include <QThreadPool>
namespace cf {
namespace {
constexpr qint64 kSpareDisk = 300LL * 1024 * 1024;
constexpr int kStallMs = 30000;
QByteArray sha256Of(const QString &path) {
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    return file.open(QIODevice::ReadOnly) && hash.addData(&file) ? hash.result().toHex() : QByteArray();
}
} // namespace
// Made by packaging/parakeet/convert.py. The address can be replaced for a test, never the fingerprint.
SpeechModel::Source SpeechModel::published() {
    return {qEnvironmentVariable("CLIPFORGE_SPEECH_MODEL_URL",
                                 "https://github.com/Lololegeek/ClipForge/releases/download/parakeet-ultra-1/"
                                 "parakeet-ultra-q8_0.bin"),
            "dc983a10a27378207a5b154c5ea7657005a60d7a9f4e393d9d8f026e0d19f7ba", 668757215};
}
SpeechModel::SpeechModel(QString folder, Source source, QObject *parent)
    : QObject(parent), folder_(std::move(folder)), file_(folder_ + "/" + kFile), source_(std::move(source)),
      net_(new QNetworkAccessManager(this)), part_(new QFile(file_ + ".part", this)) {}
SpeechModel::~SpeechModel() {
    if (reply_) {
        reply_->disconnect(this);
        reply_->abort();
    }
}
bool SpeechModel::installed() const {
    return QFileInfo(file_).size() == source_.size; // it only gets this name after the check
}
double SpeechModel::progress() const {
    return source_.size > 0 ? double(part_->isOpen() ? part_->pos() : part_->size()) / double(source_.size) : 0;
}
void SpeechModel::fail(const QString &error) {
    emit changed();
    emit failed(error);
}
void SpeechModel::download() {
    if (installed() || downloading() || checking_)
        return;
    QDir().mkpath(folder_);
    if (part_->size() > source_.size)
        part_->remove();
    const qint64 have = part_->size();
    if (have == source_.size)
        return check();
    const qint64 needed = source_.size - have + kSpareDisk;
    const QStorageInfo disk(folder_);
    if (disk.isValid() && disk.bytesAvailable() < needed)
        return fail(QString("Il faut %1 Mo libres sur le disque.").arg(needed / 1000000));
    if (!part_->open(QIODevice::WriteOnly | QIODevice::Append))
        return fail("Impossible d'écrire dans le dossier de ClipForge.");
    QNetworkRequest request{QUrl(source_.url)};
    request.setHeader(QNetworkRequest::UserAgentHeader, "ClipForge");
    request.setTransferTimeout(kStallMs);
    if (have > 0)
        request.setRawHeader("Range", "bytes=" + QByteArray::number(have) + "-");
    reply_ = net_->get(request);
    reply_->setReadBufferSize(4 * 1024 * 1024);
    connect(reply_, &QNetworkReply::metaDataChanged, this, [this] {
        // A server that ignores the range sends the file from its beginning.
        if (reply_->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200)
            part_->resize(0);
    });
    connect(reply_, &QNetworkReply::readyRead, this, &SpeechModel::receive);
    connect(reply_, &QNetworkReply::finished, this, &SpeechModel::received);
    emit changed();
}
void SpeechModel::receive() {
    const int status = reply_->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 200 && status != 206)
        return; // the text of an error page
    const QByteArray data = reply_->readAll();
    if (part_->pos() + data.size() > source_.size || part_->write(data) != data.size())
        reply_->abort();
    else
        emit changed();
}
void SpeechModel::received() {
    if (reply_->bytesAvailable() > 0)
        receive();
    auto reply = reply_.data();
    reply_.clear();
    reply->deleteLater();
    const bool written = part_->flush() && part_->error() == QFileDevice::NoError;
    part_->close();
    if (!written)
        return fail("Le modèle n'a pas pu être enregistré : vérifie l'espace libre sur le disque.");
    if (part_->size() == source_.size)
        return check();
    if (part_->size() > source_.size)
        part_->remove();
    if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() >= 400)
        return fail("Le modèle n'est pas disponible pour le moment. Réessaie plus tard.");
    if (part_->size() == 0)
        return fail("Téléchargement impossible : vérifie ta connexion internet.");
    fail("Le téléchargement s'est arrêté. Relance-le : il reprendra où il en était.");
}
void SpeechModel::check() {
    checking_ = true;
    emit changed();
    QThreadPool::globalInstance()->start([model = QPointer(this), path = part_->fileName()] {
        const QByteArray hash = sha256Of(path);
        QMetaObject::invokeMethod(
            qApp,
            [model, hash] {
                if (!model)
                    return;
                model->checking_ = false;
                if (hash != model->source_.sha256.toLatin1()) {
                    model->part_->remove();
                    return model->fail("Le fichier reçu est abîmé. Relance le téléchargement.");
                }
                QFile::remove(model->file_);
                if (!QFile::rename(model->part_->fileName(), model->file_))
                    return model->fail("Impossible d'écrire dans le dossier de ClipForge.");
                emit model->changed();
                emit model->ready();
            },
            Qt::QueuedConnection);
    });
}
void SpeechModel::cancel() {
    if (!reply_)
        return;
    auto reply = reply_.data();
    reply_.clear();
    reply->disconnect(this);
    reply->abort();
    reply->deleteLater();
    part_->close();
    emit changed();
}
bool SpeechModel::remove() {
    cancel();
    part_->remove();
    const bool gone = !QFile::exists(file_) || QFile::remove(file_);
    emit changed();
    return gone;
}
} // namespace cf

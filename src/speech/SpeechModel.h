#pragma once
#include <QObject>
#include <QPointer>
#include <QString>
class QFile;
class QNetworkAccessManager;
class QNetworkReply;
namespace cf {
// Parakeet Ultra, the speech model behind the automatic subtitles. Too large for the installer: it is downloaded
// the first time it is needed, resumes where it stopped, and is only used once its SHA-256 has been checked.
class SpeechModel : public QObject {
    Q_OBJECT
  public:
    struct Source {
        QString url, sha256;
        qint64 size = 0;
    };
    static Source published();
    explicit SpeechModel(QString folder, Source source = published(), QObject *parent = nullptr);
    ~SpeechModel();
    static constexpr char kFile[] = "parakeet-ultra.bin";
    QString folder() const {
        return folder_;
    }
    bool installed() const;
    bool downloading() const {
        return !reply_.isNull();
    }
    bool checking() const {
        return checking_;
    }
    double progress() const;
    qint64 size() const {
        return source_.size;
    }
    void download();
    void cancel(); // what was received is kept for the next time
    bool remove();
  signals:
    void changed();
    void ready();
    void failed(QString error);

  private:
    QString folder_, file_;
    Source source_;
    QNetworkAccessManager *net_;
    QPointer<QNetworkReply> reply_;
    QFile *part_;
    bool checking_ = false;
    void receive();
    void received();
    void check();
    void fail(const QString &error);
};
} // namespace cf

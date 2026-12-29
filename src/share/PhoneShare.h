#pragma once
#include <QHostAddress>
#include <QObject>
#include <QSet>
#include <QTcpServer>
#include <QTimer>
class QTcpSocket;
namespace cf {
// Gives one video to a phone on the same network: a small web server that knows a single secret address, shown as
// a QR code. Nothing leaves the local network, and nothing else on the PC can be read. It stops when the panel is
// closed, or after ten minutes without a request.
class PhoneShare : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString url READ url NOTIFY changed)
    Q_PROPERTY(QString code READ code NOTIFY changed)         // the QR code, as an image address for QML
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool opened READ opened NOTIFY changed)        // the phone has opened the page
    Q_PROPERTY(double progress READ progress NOTIFY changed)  // of the download on the phone; 1 = all sent
  public:
    explicit PhoneShare(QObject *parent = nullptr);
    // address: where to listen; the local network when null.
    bool start(const QString &file, const QString &name, QHostAddress address = {});
    Q_INVOKABLE void stop();
    bool active() const { return server_.isListening(); }
    QString name() const { return name_; }
    QString url() const { return url_; }
    QString code() const { return code_; }
    QString error() const { return error_; }
    bool opened() const { return opened_; }
    double progress() const { return progress_; }
  signals:
    void changed();

  private:
    static constexpr int kIdleMs = 10 * 60 * 1000;
    QTcpServer server_;
    QTimer idle_;
    QSet<QTcpSocket *> phones_;
    QString file_, name_, url_, code_, error_, secret_;
    bool opened_ = false;
    double progress_ = 0;
    void connected();
    void answer(QTcpSocket *phone, const QByteArray &request);
    void sendVideo(QTcpSocket *phone, const QByteArray &range, bool headOnly, bool download);
    bool fail(const QString &why);
};
} // namespace cf

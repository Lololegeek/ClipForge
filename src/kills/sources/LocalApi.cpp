#include "LocalApi.h"
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QUrl>
namespace cf {
void LocalApi::get(const QString &path, std::function<void(QJsonDocument)> done) {
    const QUrl url(root_ + path);
    Q_ASSERT(url.host() == "127.0.0.1");
    network_.setProxy(QNetworkProxy::NoProxy);
    QNetworkRequest request(url);
    request.setTransferTimeout(2000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    auto *reply = network_.get(request);
#if QT_CONFIG(ssl)
    // Riot signs its local server with its own certificate; the request never leaves this PC.
    connect(reply, &QNetworkReply::sslErrors, reply, [reply] { reply->ignoreSslErrors(); });
#endif
    connect(reply, &QNetworkReply::finished, this, [reply, done = std::move(done)] {
        reply->deleteLater();
        done(reply->error() == QNetworkReply::NoError ? QJsonDocument::fromJson(reply->readAll()) : QJsonDocument());
    });
}
} // namespace cf

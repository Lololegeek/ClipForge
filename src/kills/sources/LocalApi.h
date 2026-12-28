#pragma once
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <functional>
namespace cf {
// JSON served by a game on this PC. The answer is null when the game does not answer.
class LocalApi : public QObject {
    Q_OBJECT
  public:
    LocalApi(QString root, QObject *parent) : QObject(parent), root_(std::move(root)) {}
    void get(const QString &path, std::function<void(QJsonDocument)> done);

  private:
    QString root_;
    QNetworkAccessManager network_;
};
} // namespace cf

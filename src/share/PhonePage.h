#pragma once
#include <QByteArray>
#include <QString>
namespace cf {
// Page the phone opens: the video, and a button that saves it.
QByteArray phonePage(const QString &name, const QString &video, qint64 bytes);
} // namespace cf

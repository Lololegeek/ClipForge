#pragma once
#include <QStringList>
namespace cf {
// Replaces the "-i <path>" pair of an FFmpeg/FFprobe argument list by the input that fits the clip: a .cfclip
// is read through its Matroska payload. A damaged archive keeps the plain "-i", and FFmpeg's own error is
// then reported like for any unreadable video.
QStringList withInput(QStringList args, const QString &path, bool probe = false);
} // namespace cf

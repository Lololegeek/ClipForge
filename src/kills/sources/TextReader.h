#pragma once
#include "kills/KillFeed.h"
#include <QDebug>
#include <QImage>
#include <memory>
namespace cf {
// The text reader built into Windows 10 and 11. Local, no download, no network.
// Slow (tens of ms): use it from a worker thread.
class TextReader {
  public:
    TextReader();
    ~TextReader();
    TextReader(const TextReader &) = delete;
    TextReader &operator=(const TextReader &) = delete;
    bool available() const; // false when Windows has no language with text recognition
    // scale: enlargement before reading; small text needs it.
    QList<TextWord> read(const QImage &image, double scale = 1);

  private:
    struct Engine;
    std::unique_ptr<Engine> engine_;
};
} // namespace cf

#pragma once
#include "editor/EditProject.h"
#include <QHash>
#include <QString>
#include <QVector>
namespace cf {
struct SpokenWord {
    QString text;
    double from = 0, to = 0;
};
// Reads what parakeet-cli prints with -ps, line by line, and puts its word pieces together.
class SpeechOutput {
  public:
    explicit SpeechOutput(QHash<QString, double> starts) : starts_(std::move(starts)) {}
    void read(const QString &line);
    int filesDone() const {
        return done_;
    }
    QVector<SpokenWord> words;

  private:
    QHash<QString, double> starts_; // file -> seconds where it begins
    double start_ = 0;
    bool fresh_ = true; // the next piece starts a word
    int done_ = 0;
};
// Subtitles short enough to be read at a glance: they follow the sentences and the pauses.
QVector<Caption> subtitlesOf(const QVector<SpokenWord> &words, const Caption &look);
} // namespace cf

#include "SubtitleMaker.h"
namespace cf {
SubtitleMaker::SubtitleMaker(QString tools, QString folder, QObject *parent)
    : QObject(parent), model_(folder), transcriber_(std::move(tools), folder) {
    connect(&model_, &SpeechModel::changed, this, &SubtitleMaker::changed);
    connect(&model_, &SpeechModel::failed, this, &SubtitleMaker::fail);
    connect(&model_, &SpeechModel::ready, this, [this] {
        if (!request_.source.isEmpty())
            transcriber_.start(request_);
    });
    connect(&transcriber_, &Transcriber::changed, this, &SubtitleMaker::changed);
    connect(&transcriber_, &Transcriber::failed, this,
            [this](const QString &why) { fail("Sous-titres impossibles : " + why); });
    connect(&transcriber_, &Transcriber::finished, this, [this](const QVector<SpokenWord> &words) {
        request_ = {};
        if (words.isEmpty())
            return fail("Personne ne parle dans ce clip.");
        emit finished(words);
    });
}
QString SubtitleMaker::state() const {
    return model_.downloading() ? "downloading" : model_.checking() ? "checking" : transcriber_.busy() ? "listening" : "idle";
}
double SubtitleMaker::progress() const {
    return transcriber_.busy() ? transcriber_.progress() : model_.progress();
}
void SubtitleMaker::make(const Transcriber::Request &request) {
    if (busy())
        return;
    error_.clear();
    request_ = request;
    if (model_.installed())
        transcriber_.start(request);
    else
        model_.download();
    emit changed();
}
void SubtitleMaker::forget() {
    request_ = {};
    error_.clear();
    transcriber_.cancel();
    emit changed();
}
void SubtitleMaker::cancel() {
    model_.cancel();
    forget();
}
void SubtitleMaker::removeModel() {
    cancel();
    if (!model_.remove())
        fail("Le modèle est encore utilisé : réessaie dans un instant.");
}
void SubtitleMaker::fail(const QString &error) {
    request_ = {};
    error_ = error;
    emit changed();
}
} // namespace cf

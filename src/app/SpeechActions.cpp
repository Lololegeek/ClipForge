// Automatic subtitles of the open montage.
#include "Controller.h"
#include <algorithm>
namespace cf {
namespace {
constexpr double kWholeClip = 300; // longer recordings: only what the montage keeps
} // namespace
void Controller::connectSubtitles() {
    connect(&subtitles_, &SubtitleMaker::finished, this, &Controller::addSubtitles);
    connect(this, &Controller::selectionChanged, this, [this] {
        if (clipKey() != subtitlesClip_)
            subtitles_.forget();
    });
}
// A clip keeps its id when it is renamed or turned into a .cfclip.
QString Controller::clipKey() const {
    const int id = selected_["id"].toInt();
    return id > 0 ? QString::number(id) : project_.source;
}
void Controller::makeSubtitles() {
    if (project_.source.isEmpty() || subtitles_.busy())
        return;
    if (!project_.hasAudio) {
        notify("Ce clip n'a pas de son.", true);
        return;
    }
    Transcriber::Request request{project_.source, {}, 0, selected_["duration"].toDouble()};
    if (request.to > kWholeClip && !project_.segments.isEmpty()) {
        request.from = request.to;
        double end = 0;
        for (const auto &s : project_.segments) {
            request.from = std::min(request.from, s.in);
            end = std::max(end, s.out);
        }
        request.to = std::min(request.to, end);
    }
    // The microphone and the voice chat alone are far easier to understand than the voices under the game.
    if (project_.separateAudio())
        request.tracks << (project_.separateVoice() ? QVector<int>{2, 3} : QVector<int>{2});
    request.tracks << QVector<int>{0};
    subtitlesClip_ = clipKey();
    subtitles_.make(request);
}
void Controller::addSubtitles(const QVector<SpokenWord> &words) {
    // Made again, they replace the previous ones and keep their look; the texts written by hand stay.
    Caption look;
    QVector<Caption> next;
    for (const auto &c : project_.captions) {
        if (c.spoken)
            look = c;
        else
            next << c;
    }
    auto subtitles = subtitlesOf(words, look);
    const double end = selected_["duration"].toDouble();
    for (auto &s : subtitles)
        s.to = end > 0 ? std::min(s.to, end) : s.to;
    subtitles.removeIf([](const Caption &s) { return s.to - s.from < 0.05; });
    const qsizetype room = EditProject::kMaxCaptions - next.size();
    const bool cut = subtitles.size() > room;
    if (cut)
        subtitles.resize(room);
    next += subtitles;
    std::stable_sort(next.begin(), next.end(), [](const Caption &a, const Caption &b) { return a.from < b.from; });
    checkpoint();
    project_.captions = next;
    emit editChanged();
    notify(cut ? QString("Clip très long : seuls les %1 premiers sous-titres ont été ajoutés.").arg(subtitles.size())
               : QString("%1 sous-titres ajoutés. Relis-les avant de partager.").arg(subtitles.size()),
           cut);
}
} // namespace cf

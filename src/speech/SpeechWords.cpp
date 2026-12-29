#include "SpeechWords.h"
#include <QRegularExpression>
#include <algorithm>
#include <cmath>
namespace cf {
namespace {
constexpr int kLetters = 34;       // of one subtitle
constexpr double kPause = 0.7;     // silence that ends a sentence
constexpr double kStay = 0.35;     // a subtitle stays a little after the voice
constexpr double kShortest = 0.7;  // seconds on screen, when the next one leaves the time
bool endsSentence(const QString &word) {
    return word.endsWith('.') || word.endsWith('?') || word.endsWith('!') || word.endsWith(u'…');
}
Caption captionOf(const SpokenWord *first, const SpokenWord *last, Caption look) {
    look.text.clear();
    for (auto w = first; w <= last; ++w)
        look.text += (look.text.isEmpty() ? "" : " ") + w->text;
    look.from = first->from;
    look.to = last->to;
    look.spoken = true;
    return look;
}
} // namespace
void SpeechOutput::read(const QString &line) {
    static const QRegularExpression piece(R"re(t0=\s*(\d+) t1=\s*(\d+) word_start=(true|false) "(.*)"\s*$)re");
    static const QString file = "Processing file: ";
    if (line.startsWith(file)) {
        start_ = starts_.value(line.mid(file.size()).trimmed());
        fresh_ = true;
        return;
    }
    if (line.startsWith("Segments (")) {
        ++done_;
        return;
    }
    const auto m = piece.match(line);
    if (!m.hasMatch())
        return;
    QString text = m.captured(4);
    if (text.startsWith('<') && text.endsWith('>'))
        return; // a mark of the model, such as the language
    if (text.startsWith(u'▁')) {
        text.remove(0, 1);
        fresh_ = true;
    }
    if (text.isEmpty())
        return;
    const double from = start_ + m.captured(1).toInt() / 100.0, to = start_ + m.captured(2).toInt() / 100.0;
    const bool letters = std::any_of(text.begin(), text.end(), [](QChar c) { return c.isLetterOrNumber(); });
    if (words.isEmpty() || (fresh_ && letters)) {
        words << SpokenWord{text, from, to};
    } else {
        words.last().text += text;
        if (letters) // the time of a full stop runs into the silence that follows
            words.last().to = std::max(words.last().to, to);
    }
    fresh_ = false;
}
QVector<Caption> subtitlesOf(const QVector<SpokenWord> &words, const Caption &look) {
    QVector<Caption> out;
    for (qsizetype first = 0; first < words.size();) {
        qsizetype last = first;
        while (last + 1 < words.size() && !endsSentence(words[last].text) &&
               words[last + 1].from - words[last].to < kPause)
            ++last;
        // A long sentence is shared evenly: no subtitle with a lonely last word.
        const auto lettersFrom = [&](qsizetype from, qsizetype to) {
            qsizetype n = to - from;
            for (auto i = from; i <= to; ++i)
                n += words[i].text.size();
            return n;
        };
        for (qsizetype begin = first; begin <= last;) {
            const qsizetype left = lettersFrom(begin, last), share = (left + kLetters - 1) / kLetters;
            const double wanted = double(left) / double(share);
            qsizetype end = share > 1 ? begin : last;
            while (end < last && lettersFrom(begin, end + 1) <= kLetters &&
                   std::abs(lettersFrom(begin, end + 1) - wanted) <= std::abs(lettersFrom(begin, end) - wanted))
                ++end;
            out << captionOf(&words[begin], &words[end], look);
            begin = end + 1;
        }
        first = last + 1;
    }
    for (qsizetype i = 0; i < out.size(); ++i) {
        out[i].to = std::max(out[i].to + kStay, out[i].from + kShortest);
        if (i + 1 < out.size())
            out[i].to = std::min(out[i].to, std::max(out[i + 1].from, out[i].from + 0.1));
    }
    return out;
}
} // namespace cf

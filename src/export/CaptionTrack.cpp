#include "CaptionTrack.h"
#include "editor/CaptionPainter.h"
#include <QDir>
#include <QFile>
#include <QHash>
#include <QImage>
#include <algorithm>
namespace cf {
QVector<CaptionSpan> captionSpans(const EditProject &p) {
    QVector<CaptionSpan> placed; // one per caption and passage, in the final video's time
    double start = 0;
    QVector<double> cuts{0};
    for (const auto &s : p.segments) {
        for (int i = 0; i < p.captions.size(); ++i) {
            const auto &c = p.captions[i];
            const double from = std::max(c.from, s.in), to = std::min(c.to, s.out);
            if (to - from < 0.01 || c.text.trimmed().isEmpty())
                continue;
            placed << CaptionSpan{start + (from - s.in) / s.speed, start + (to - s.in) / s.speed, {i}};
            cuts << placed.last().from << placed.last().to;
        }
        start += (s.out - s.in) / s.speed;
    }
    if (placed.isEmpty())
        return {};
    cuts << start;
    std::sort(cuts.begin(), cuts.end());
    QVector<CaptionSpan> spans;
    for (qsizetype i = 0; i + 1 < cuts.size(); ++i) {
        if (cuts[i + 1] - cuts[i] < 0.001)
            continue;
        CaptionSpan span{spans.isEmpty() ? 0 : spans.last().to, cuts[i + 1], {}};
        const double middle = (cuts[i] + cuts[i + 1]) / 2;
        for (const auto &c : placed)
            if (c.from <= middle && middle < c.to)
                span.shown << c.shown.first();
        if (!spans.isEmpty() && spans.last().shown == span.shown)
            spans.last().to = span.to;
        else
            spans << span;
    }
    return spans;
}
QString writeCaptionTrack(const EditProject &p, const QSize &frame, const QString &folder) {
    const auto spans = captionSpans(p);
    if (spans.isEmpty() || frame.isEmpty() || !QDir().mkpath(folder))
        return {};
    QHash<QVector<int>, QString> drawn;
    QByteArray list = "ffconcat version 1.0\n";
    QString name;
    for (const auto &span : spans) {
        name = drawn.value(span.shown);
        if (name.isEmpty()) {
            name = QString("text-%1.png").arg(drawn.size());
            QImage picture(frame, QImage::Format_ARGB32_Premultiplied);
            picture.fill(Qt::transparent);
            QPainter painter(&picture);
            for (int i : span.shown)
                paintCaption(painter, picture.rect(), p.captions[i]);
            painter.end();
            if (!picture.save(folder + "/" + name, "PNG", 80))
                return {};
            drawn.insert(span.shown, name);
        }
        list += "file '" + name.toUtf8() + "'\nduration " + QByteArray::number(span.to - span.from, 'f', 4) + "\n";
    }
    list += "file '" + name.toUtf8() + "'\n"; // the demuxer ignores the length of the last picture
    QFile file(folder + "/texts.ffconcat");
    if (!file.open(QIODevice::WriteOnly) || file.write(list) != list.size())
        return {};
    return file.fileName();
}
} // namespace cf

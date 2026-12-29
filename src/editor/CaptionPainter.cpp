#include "CaptionPainter.h"
#include <QPainterPath>
#include <QTextLayout>
#include <algorithm>
namespace cf {
namespace {
constexpr double kWidth = 0.86; // widest line, fraction of the frame
QStringList linesOf(const QString &text, const QFont &font, double width) {
    QStringList lines;
    for (const auto &paragraph : text.split('\n')) {
        QTextLayout layout(paragraph, font);
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        layout.setTextOption(option);
        layout.beginLayout();
        for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()) {
            line.setLineWidth(width);
            lines << paragraph.mid(line.textStart(), line.textLength()).trimmed();
        }
        layout.endLayout();
    }
    lines.removeAll(QString());
    return lines;
}
} // namespace

QRectF paintCaption(QPainter &p, const QRectF &frame, const Caption &c) {
    // On a vertical video the letters follow the width, or a line would hold two words.
    const double unit = std::min(frame.height(), frame.width() * 0.9);
    QFont font("Segoe UI");
    font.setPixelSize(std::max(6, int(unit * c.size)));
    font.setWeight(QFont::ExtraBold);
    const QStringList lines = linesOf(c.text, font, frame.width() * kWidth);
    if (lines.isEmpty())
        return {};
    const QFontMetricsF metrics(font);
    const double step = metrics.height() * 1.02, total = step * double(lines.size());
    double top = frame.top() + frame.height() * c.y - total / 2;
    top = std::clamp(top, frame.top() + unit * 0.02, std::max(frame.top() + unit * 0.02, frame.bottom() - unit * 0.02 - total));
    QRectF area;
    QPainterPath letters;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const double w = metrics.horizontalAdvance(lines[i]);
        const QRectF line(frame.center().x() - w / 2, top + step * double(i), w, step);
        area = area.united(line);
        letters.addText(line.left(), line.top() + metrics.ascent(), font, lines[i]);
    }
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    const double em = font.pixelSize();
    if (c.style == 1) {
        area.adjust(-em * 0.42, -em * 0.12, em * 0.42, em * 0.12);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(12, 12, 14, 215));
        p.drawRoundedRect(area, em * 0.24, em * 0.24);
    } else {
        const double outline = em * 0.17;
        p.strokePath(letters, QPen(QColor(0, 0, 0, 235), outline, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        area.adjust(-outline, -outline, outline, outline);
    }
    p.fillPath(letters, c.style == 2 ? QColor(255, 222, 64) : QColor(255, 255, 255));
    p.restore();
    return area;
}
} // namespace cf

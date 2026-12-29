// Effects of the open montage: slow motion on a kill, and texts.
#include "Controller.h"
#include "editor/KillFocus.h"
#include <algorithm>
#include <cmath>
namespace cf {
bool Controller::killFocused(double at) const {
    return focusedSegment(project_, at) >= 0;
}
bool Controller::toggleKillFocus(double at) {
    auto next = project_;
    if (!removeKillFocus(next, at) && !addKillFocus(next, at)) {
        notify("Ce moment a été retiré du montage : remets-le pour le ralentir.", true);
        return false;
    }
    checkpoint();
    project_ = next;
    emit editChanged();
    return true;
}
QVariantList Controller::captions() const {
    QVariantList list;
    for (const auto &c : project_.captions)
        list << QVariantMap{{"text", c.text}, {"from", c.from},   {"to", c.to},        {"y", c.y},
                            {"size", c.size}, {"style", c.style}, {"spoken", c.spoken}};
    return list;
}
bool Controller::setCaptions(QVariantList list, bool undoable) {
    QVector<Caption> next;
    const double end = selected_["duration"].toDouble();
    for (const auto &entry : list) {
        const auto m = entry.toMap();
        Caption c;
        c.text = m["text"].toString().left(400);
        c.from = std::max(0.0, m["from"].toDouble());
        c.to = m["to"].toDouble();
        if (end > 0)
            c.to = std::min(c.to, end);
        c.y = std::clamp(m.value("y", c.y).toDouble(), 0.0, 1.0);
        c.size = std::clamp(m.value("size", c.size).toDouble(), 0.02, 0.2);
        c.style = std::clamp(m["style"].toInt(), 0, 2);
        c.spoken = m["spoken"].toBool();
        if (!std::isfinite(c.from) || !(c.to - c.from >= 0.05))
            return false;
        next << c;
    }
    if (next.size() > EditProject::kMaxCaptions) {
        notify(QString("%1 textes au maximum.").arg(EditProject::kMaxCaptions), true);
        return false;
    }
    if (undoable)
        checkpoint();
    project_.captions = next;
    emit editChanged();
    return true;
}
} // namespace cf

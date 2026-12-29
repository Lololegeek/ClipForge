// What the new interface needs on top of the classic one: clips by id, passages replaced in one step, a chosen
// length of replay.
#include "Controller.h"
#include <QFileInfo>
#include <algorithm>
#include <windows.h>
namespace cf {
bool Controller::animations() {
    BOOL on = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &on, 0);
    return on;
}
void Controller::saveSeconds(double seconds) {
    requestClip(std::max(5.0, seconds));
}
void Controller::openClipId(int id) {
    const auto clip = library_.byId(id);
    if (clip.isEmpty())
        return;
    if (clip["missing"].toBool()) {
        notify("Fichier déplacé ou supprimé : " + clip["name"].toString(), true);
        return;
    }
    library_.markSorted({id});
    if (selected_["id"].toInt() == id && project_.source == clip["path"].toString()) {
        selected_ = clip;
        emit selectionChanged();
        emit openEditor();
        return;
    }
    openClip(clip);
}
bool Controller::renameSelected(QString name) {
    const int id = selected_["id"].toInt();
    if (!id || name.trimmed() == selected_["name"].toString())
        return false;
    const QString before = selected_["path"].toString();
    if (!library_.rename(id, name))
        return false; // the library says why, except for forbidden characters
    const auto clip = library_.byId(id);
    selected_ = clip;
    if (project_.source == before)
        project_.source = clip["path"].toString();
    for (auto *stack : {&undo_, &redo_})
        for (auto &p : *stack)
            if (p.source == before)
                p.source = project_.source;
    emit selectionChanged();
    return true;
}
bool Controller::setSegments(QVariantList list) {
    QVector<Segment> next;
    const double end = selected_["duration"].toDouble();
    for (const auto &entry : list) {
        const auto m = entry.toMap();
        const Segment s{m["in"].toDouble(), m["out"].toDouble(), m.value("speed", 1.0).toDouble(),
                        m.value("zoom", 1.0).toDouble(), m.value("zoomX", 0.5).toDouble(), m.value("zoomY", 0.5).toDouble()};
        if (s.in < 0 || s.out <= s.in || (end > 0 && s.out > end + 0.1) || s.speed < 0.25 || s.speed > 4 || !(s.zoom >= 1 && s.zoom <= 4))
            return false;
        next << s;
    }
    if (next.isEmpty() || next.size() > 128) {
        notify(next.isEmpty() ? "Garde au moins un passage." : "128 passages au maximum.", true);
        return false;
    }
    checkpoint();
    project_.segments = next;
    emit editChanged();
    return true;
}
} // namespace cf

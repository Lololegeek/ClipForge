#include "EditProject.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <cmath>
namespace cf {
QJsonObject EditProject::json() const {
    QJsonArray a;
    for (auto &s : segments)
        a << QJsonObject{{"in", s.in},       {"out", s.out},     {"speed", s.speed},
                         {"zoom", s.zoom}, {"zoomX", s.zoomX}, {"zoomY", s.zoomY}};
    QJsonArray texts;
    for (const auto &c : captions)
        texts << QJsonObject{{"text", c.text}, {"from", c.from},   {"to", c.to},        {"y", c.y},
                             {"size", c.size}, {"style", c.style}, {"spoken", c.spoken}};
    return {{"version", 2},          {"source", source},         {"segments", a},
            {"volume", volume},      {"hasAudio", hasAudio},     {"audioTracks", audioTracks},
            {"gameVolume", gameVolume}, {"micVolume", micVolume}, {"voiceVolume", voiceVolume},
            {"captions", texts},        {"crop", QJsonArray{cropX, cropY, cropW, cropH}}};
}
EditProject EditProject::fromJson(const QJsonObject &o) {
    EditProject p;
    p.source = o["source"].toString();
    p.volume = o["volume"].toDouble(1);
    p.hasAudio = o["hasAudio"].toBool(true);
    p.audioTracks = o["audioTracks"].toInt(1);
    p.gameVolume = o["gameVolume"].toDouble(1);
    p.micVolume = o["micVolume"].toDouble(1);
    p.voiceVolume = o["voiceVolume"].toDouble(1);
    auto crop = o["crop"].toArray();
    if (crop.size() == 4) {
        p.cropX = crop[0].toDouble();
        p.cropY = crop[1].toDouble();
        p.cropW = crop[2].toDouble(1);
        p.cropH = crop[3].toDouble(1);
    }
    for (auto v : o["segments"].toArray()) {
        auto s = v.toObject();
        p.segments << Segment{s["in"].toDouble(), s["out"].toDouble(), s["speed"].toDouble(1),
                              s["zoom"].toDouble(1), s["zoomX"].toDouble(0.5), s["zoomY"].toDouble(0.5)};
    }
    for (auto v : o["captions"].toArray()) {
        auto c = v.toObject();
        p.captions << Caption{c["text"].toString(), c["from"].toDouble(),     c["to"].toDouble(),   c["y"].toDouble(0.82),
                              c["size"].toDouble(0.06), c["style"].toInt(), c["spoken"].toBool()};
    }
    return p;
}
QString EditProject::validate() const {
    if (source.isEmpty() || !QFileInfo::exists(source))
        return "Vidéo source introuvable.";
    if (segments.isEmpty() || segments.size() > 128)
        return "Ajoutez entre 1 et 128 passages.";
    for (double v : {volume, gameVolume, micVolume, voiceVolume})
        if (!std::isfinite(v) || v < 0 || v > 2)
            return "Volume invalide.";
    for (double v : {cropX, cropY, cropW, cropH})
        if (!std::isfinite(v))
            return "Recadrage invalide.";
    if (cropX < 0 || cropY < 0 || cropW < 0.05 || cropH < 0.05 || cropX + cropW > 1.0001 || cropY + cropH > 1.0001)
        return "Recadrage invalide : gardez au moins 5 % de l'image.";
    for (auto s : segments)
        if (!std::isfinite(s.in) || !std::isfinite(s.out) || !std::isfinite(s.speed) || s.in < 0 ||
            s.out <= s.in || s.speed < 0.25 || s.speed > 4)
            return "Passage invalide : vérifiez les points d'entrée, de sortie et la vitesse.";
    for (const auto &s : segments)
        if (!std::isfinite(s.zoom) || s.zoom < 1 || s.zoom > 4 || !(s.zoomX >= 0 && s.zoomX <= 1) ||
            !(s.zoomY >= 0 && s.zoomY <= 1))
            return "Zoom invalide : choisissez entre 1× et 4×.";
    if (captions.size() > kMaxCaptions)
        return QString("%1 textes au maximum.").arg(kMaxCaptions);
    for (const auto &c : captions)
        if (!std::isfinite(c.from) || !std::isfinite(c.to) || c.from < 0 || c.to <= c.from || !(c.y >= 0 && c.y <= 1) ||
            !(c.size >= 0.02 && c.size <= 0.2) || c.style < 0 || c.style > 2 || c.text.size() > 400)
            return "Texte invalide : vérifiez ses instants et sa taille.";
    return {};
}
QString EditProject::losslessObstacle() const {
    if (segments.size() != 1)
        return "Garde un seul passage : seuls le début et la fin peuvent être coupés sans perte.";
    const auto &s = segments.first();
    if (s.speed != 1 || s.zoom != 1)
        return "Le ralenti et le zoom demandent un export normal.";
    if (cropped())
        return "Le recadrage demande un export normal.";
    if (!captions.isEmpty())
        return "Les textes demandent un export normal.";
    if (hasAudio && (separateAudio() ? gameVolume != 1 || micVolume != 1 || (separateVoice() && voiceVolume != 1)
                                     : volume != 1))
        return "Le réglage du son demande un export normal.";
    return {};
}
bool EditProject::save(QString p) const {
    QSaveFile f(p);
    return f.open(QIODevice::WriteOnly) && f.write(QJsonDocument(json()).toJson()) > 0 && f.commit();
}
EditProject EditProject::load(QString p) {
    QFile f(p);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return fromJson(QJsonDocument::fromJson(f.readAll()).object());
}
} // namespace cf

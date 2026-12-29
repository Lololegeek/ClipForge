#pragma once
#include <QJsonObject>
#include <QSize>
#include <QVector>
namespace cf {
struct Segment {
    double in = 0, out = 0, speed = 1;
    // Punch-in on a point of the picture (0..1), eased at both ends; 1 = the whole picture.
    double zoom = 1, zoomX = 0.5, zoomY = 0.5;
};
// Text shown on the picture. Times are seconds of the source, so a caption follows its moment when the clip is
// cut, slowed down or reordered.
struct Caption {
    QString text;
    double from = 0, to = 0;
    double y = 0.82;     // centre of the text, fraction of the exported frame's height
    double size = 0.06;  // height of the letters, fraction of the frame's height
    int style = 0;       // 0 white with an outline, 1 on a dark box, 2 yellow with an outline
    bool spoken = false; // made from the voice: replaced when the subtitles are made again
};
class EditProject {
  public:
    static constexpr int kMaxCaptions = 500;
    QString source;
    QSize frame; // of the source, when known
    QVector<Segment> segments;
    QVector<Caption> captions;
    double volume = 1;
    bool hasAudio = true;
    // ClipForge clips carry the full mix on track 0, then game-only and microphone-only tracks when separated,
    // and the voice chat (Discord) on a fourth one when it was recorded apart.
    int audioTracks = 1;
    double gameVolume = 1, micVolume = 1, voiceVolume = 1;
    // Normalised crop rectangle on the source frame (0..1); the full frame by default.
    double cropX = 0, cropY = 0, cropW = 1, cropH = 1;
    bool cropped() const {
        return cropX > 0 || cropY > 0 || cropW < 1 || cropH < 1;
    }
    bool separateAudio() const {
        return hasAudio && audioTracks >= 3;
    }
    bool separateVoice() const {
        return hasAudio && audioTracks >= 4;
    }
    double length() const { // of the final video, in seconds
        double total = 0;
        for (const auto &s : segments)
            total += (s.out - s.in) / s.speed;
        return total;
    }
    QJsonObject json() const;
    static EditProject fromJson(const QJsonObject &);
    QString validate() const;
    // Why the clip cannot be cut without encoding it again; empty = it can.
    QString losslessObstacle() const;
    bool save(QString path) const;
    static EditProject load(QString path);
};
} // namespace cf

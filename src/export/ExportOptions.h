#pragma once
#include <QString>
namespace cf {
struct ExportOptions {
    int height = 0, fps = 60;
    // codec: h264, hevc, or copy: only the start and the end are cut, nothing is encoded again (mp4)
    QString codec = "h264", format = "mp4"; // format: mp4, gif or webp
    double maxMB = 0;                       // > 0: aim for a file under this size (Discord)
    bool vertical = false;                  // centre-crop to 9:16 after the user crop
    int crf = 20;
    bool normalize = false;  // EBU R128 loudness normalisation of the final audio
    QString watermark;       // path of a transparent PNG badge (drawn for a 1080p frame); empty = none
    int watermarkCorner = 3; // 0 top-left, 1 top-right, 2 bottom-left, 3 bottom-right
    QString captions;        // list of full-frame pictures of the texts (CaptionTrack); empty = none
};
} // namespace cf

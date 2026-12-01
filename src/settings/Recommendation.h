#pragma once
#include "settings/Settings.h"
#include <QString>
#include <QStringList>
namespace cf {
// What this PC offers, read once the capture engine is ready.
struct Hardware {
    QStringList
        encoderIds; // encoder ids reported by the engine, e.g. "h264_texture_amf", "obs_nvenc_h264_tex"
    int threads = 4;
    int ramMB = 8192;
    int screenWidth = 1920, screenHeight = 1080; // physical pixels
};
struct Recommendation {
    Settings settings; // the base settings with the capture values replaced
    int preset = 1;    // 0 Léger, 1 Équilibré, 2 Maximum: same order as the onboarding presets
    bool hardwareEncoder = false;
    QString reason; // one sentence for the user
};
// True when the engine lists an AMF, NVENC or QSV encoder, i.e. the graphics card can encode.
bool hasHardwareEncoder(const QStringList &encoderIds);
// Only the capture values change: resolution, FPS, bitrate, encoder, codec and memory. Folders, hotkeys,
// audio, replay length and every other choice the user made are kept.
Recommendation recommend(const Settings &base, const Hardware &hw);
} // namespace cf

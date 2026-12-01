#include "Recommendation.h"
#include <algorithm>
#include <cmath>
namespace cf {
namespace {
struct Preset {
    int width, height, fps, bitrate;
};
// Same values as the presets offered by the first-run guide (ui/components/Onboarding.qml).
constexpr Preset kPresets[] = {
    {1280, 720, 30, 6000},    // Léger
    {1920, 1080, 60, 16000},  // Équilibré
    {2560, 1440, 60, 30000},  // Maximum
};
} // namespace

bool hasHardwareEncoder(const QStringList &encoderIds) {
    for (const auto &id : encoderIds) {
        const QString lower = id.toLower();
        if (lower.contains("amf") || lower.contains("nvenc") || lower.contains("qsv"))
            return true;
    }
    return false;
}

Recommendation recommend(const Settings &base, const Hardware &hw) {
    Recommendation r;
    r.hardwareEncoder = hasHardwareEncoder(hw.encoderIds);

    // Start from the balanced preset only when a graphics encoder can carry it on a screen that needs it.
    int preset = 0;
    if (r.hardwareEncoder && hw.screenHeight >= 1080)
        preset = 1;
    if (preset == 1 && hw.screenHeight >= 1440 && hw.threads >= 12 && hw.ramMB >= 16384)
        preset = 2;
    if (hw.ramMB < 6144)
        preset = 0;
    r.preset = preset;

    const Preset &p = kPresets[preset];
    r.settings = base;
    r.settings.width = p.width;
    r.settings.height = p.height;
    r.settings.fps = p.fps;
    r.settings.bitrate = p.bitrate;
    r.settings.codec = "h264"; // plays everywhere, and the software fallback can always produce it
    r.settings.encoder = r.hardwareEncoder ? "auto" : "obs_x264";
    // The buffer must hold the whole replay: bitrate × length with a 50 % margin, between 256 and 2048 MB.
    const double neededMB = double(p.bitrate) * base.replaySeconds / 8.0 / 1000.0 * 1.5;
    r.settings.memoryMB = std::clamp(int(std::ceil(neededMB)), 256, 2048);

    if (!r.hardwareEncoder)
        r.reason = "Pas d'encodeur matériel détecté : 720p 30 images/s pour ménager le processeur.";
    else if (preset == 2)
        r.reason = "Carte graphique compatible et PC puissant : 1440p 60 images/s.";
    else if (preset == 1)
        r.reason = "Carte graphique compatible : encodage matériel en 1080p 60 images/s.";
    else
        r.reason = "Écran ou mémoire modeste : 720p 30 images/s pour garder le jeu fluide.";

    if (!r.settings.validate().isEmpty())
        r.settings = base; // never hand the engine values it would refuse
    return r;
}

} // namespace cf

#pragma once
namespace cf {
// Two OBS sources that split the sound of the PC with Windows' per-process capture:
//   kVoiceOnly: the voice chat application, silent while none runs
//   kAllButVoice: everything else (ClipForge's own sounds excepted when no voice chat runs)
inline constexpr char kVoiceOnly[] = "clipforge_voice_audio", kAllButVoice[] = "clipforge_pc_audio";
// Once, after obs_startup().
void registerVoiceAudio();
// Whether this Windows can do it (Windows 10 2004 and later): really opens and closes a capture.
bool voiceAudioAvailable();
} // namespace cf

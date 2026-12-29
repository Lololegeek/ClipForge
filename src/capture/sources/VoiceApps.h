#pragma once
#include <QString>
namespace cf {
struct VoiceApp {
    unsigned long process = 0; // the first process of the application; 0 = none is running
    QString name;
};
// Voice chat application running now (Discord, TeamSpeak, Mumble).
VoiceApp runningVoiceApp();
} // namespace cf

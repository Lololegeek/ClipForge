#include "VoiceApps.h"
#include <QHash>
#include <QStringList>
#include <windows.h>
#include <tlhelp32.h>
namespace cf {
VoiceApp runningVoiceApp() {
    // CLIPFORGE_VOICE_APP: another program to treat as the voice chat (used to test the capture).
    static const QStringList known = [] {
        QStringList names{"discord.exe", "discordcanary.exe", "discordptb.exe", "teamspeak.exe", "ts3client_win64.exe", "mumble.exe"};
        if (const auto other = qEnvironmentVariable("CLIPFORGE_VOICE_APP").toLower(); !other.isEmpty())
            names.prepend(other);
        return names;
    }();
    HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (list == INVALID_HANDLE_VALUE)
        return {};
    struct Process {
        DWORD parent;
        qsizetype app;
    };
    QHash<DWORD, Process> found;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof entry;
    for (BOOL more = Process32FirstW(list, &entry); more; more = Process32NextW(list, &entry))
        if (const auto app = known.indexOf(QString::fromWCharArray(entry.szExeFile).toLower()); app >= 0)
            found.insert(entry.th32ProcessID, {entry.th32ParentProcessID, app});
    CloseHandle(list);
    // The sound comes from a child process: the whole family is followed from its oldest member.
    VoiceApp best;
    qsizetype rank = known.size();
    for (auto it = found.cbegin(); it != found.cend(); ++it) {
        const bool child = found.contains(it->parent) && found[it->parent].app == it->app;
        if (!child && (it->app < rank || (it->app == rank && it.key() < best.process))) {
            rank = it->app;
            best = {it.key(), known[rank]};
        }
    }
    return best;
}
} // namespace cf

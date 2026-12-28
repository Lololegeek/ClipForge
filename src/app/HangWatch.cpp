#include "HangWatch.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <thread>
#include <windows.h>
#include <dbghelp.h>
namespace cf {
namespace {
// Milliseconds the PC has been awake: a night in sleep mode is not a freeze.
unsigned long long awakeMs() {
    ULONGLONG t = 0;
    QueryUnbiasedInterruptTime(&t);
    return t / 10000;
}
} // namespace
struct HangWatch::State {
    std::wstring folder;
    std::function<void(const std::string &)> log;
    unsigned limit = 5000;
    std::atomic<unsigned long long> last{0};
    HANDLE quit = nullptr;
    std::thread thread;

    bool dump(char *name, size_t size) const {
        SYSTEMTIME t;
        GetLocalTime(&t);
        snprintf(name, size, "hang-%04d%02d%02d-%02d%02d%02d.dmp", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        const std::wstring path = folder + L"\\" + std::wstring(name, name + strlen(name));
        HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE)
            return false;
        const auto type = MINIDUMP_TYPE(MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithThreadInfo);
        const bool ok = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), f, type, nullptr, nullptr, nullptr);
        CloseHandle(f);
        if (!ok)
            DeleteFileW(path.c_str());
        return ok;
    }
    void watch() {
        bool frozen = false;
        unsigned long long since = 0;
        while (WaitForSingleObject(quit, 250) == WAIT_TIMEOUT) {
            const auto beat = last.load(), now = awakeMs();
            if (!frozen && now > beat && now - beat >= limit && !IsDebuggerPresent()) {
                frozen = true;
                since = beat;
                char name[64], text[160];
                const bool ok = dump(name, sizeof(name));
                snprintf(text, sizeof(text), "ERROR: interface frozen for %llu ms, %s", now - beat, ok ? name : "no dump could be written");
                log(text);
            } else if (frozen && beat != since) {
                frozen = false;
                log("INFO: interface answers again after " + std::to_string(beat - since) + " ms");
            }
        }
    }
};
HangWatch::HangWatch(std::wstring dumpFolder, std::function<void(const std::string &)> log, unsigned limitMs)
    : state_(new State) {
    state_->folder = std::move(dumpFolder);
    state_->log = std::move(log);
    state_->limit = limitMs;
    state_->last = awakeMs();
    state_->quit = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    state_->thread = std::thread([s = state_] { s->watch(); });
}
HangWatch::~HangWatch() {
    stop();
    CloseHandle(state_->quit);
    delete state_;
}
void HangWatch::beat() {
    state_->last = awakeMs();
}
void HangWatch::stop() {
    SetEvent(state_->quit);
    if (state_->thread.joinable())
        state_->thread.join();
}
} // namespace cf

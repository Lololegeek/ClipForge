#pragma once
#include <functional>
#include <string>
namespace cf {
// Notices when the interface stops answering and keeps the proof: a dump of every thread in the crash folder, written
// while it is still frozen. Windows closes a frozen program without going through the crash handler, so without this
// a freeze leaves nothing behind. Plain Win32: it must keep working whatever the interface is stuck in.
class HangWatch {
  public:
    // log is called from the watching thread. dumpFolder must already exist.
    HangWatch(std::wstring dumpFolder, std::function<void(const std::string &)> log, unsigned limitMs = 5000);
    ~HangWatch();
    HangWatch(const HangWatch &) = delete;
    HangWatch &operator=(const HangWatch &) = delete;
    void beat(); // from the interface thread, several times per second
    void stop();

  private:
    struct State;
    State *state_;
};
} // namespace cf

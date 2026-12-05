#include "DiscordPresence.h"
#include "DiscordIpc.h"
#include <QDateTime>
#include <windows.h>
namespace cf {
namespace {
constexpr qint64 kRetryMs = 15000; // Discord not running: try again at most every 15 s
}
DiscordPresence::DiscordPresence(QString applicationId) : appId_(std::move(applicationId)) {}
DiscordPresence::~DiscordPresence() {
    clear();
}
bool DiscordPresence::open() {
    if (retry_.isValid() && retry_.elapsed() < kRetryMs)
        return false;
    retry_.restart();
    for (int i = 0; i < 10; ++i) {
        const auto name = QStringLiteral(R"(\\.\pipe\discord-ipc-%1)").arg(i).toStdWString();
        HANDLE h = CreateFileW(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE)
            continue;
        pipe_ = h;
        state_ = State::Handshake;
        buffer_.clear();
        shown_ = false;
        if (write(discord::Handshake, {{"v", 1}, {"client_id", appId_}}))
            return true;
    }
    return false;
}
void DiscordPresence::close() {
    if (pipe_)
        CloseHandle(static_cast<HANDLE>(pipe_));
    pipe_ = nullptr;
    state_ = State::Closed;
    shown_ = false;
}
bool DiscordPresence::write(quint32 op, const QJsonObject &body) {
    const QByteArray frame = discord::encode(op, body);
    DWORD written = 0;
    if (!pipe_ || !WriteFile(static_cast<HANDLE>(pipe_), frame.constData(), DWORD(frame.size()), &written, nullptr) ||
        written != DWORD(frame.size())) {
        close();
        return false;
    }
    return true;
}
bool DiscordPresence::readAvailable() {
    auto h = static_cast<HANDLE>(pipe_);
    for (;;) {
        DWORD available = 0;
        if (!PeekNamedPipe(h, nullptr, 0, nullptr, &available, nullptr))
            return false; // broken pipe: Discord was closed
        if (!available)
            break;
        QByteArray chunk(int(available), Qt::Uninitialized);
        DWORD read = 0;
        if (!ReadFile(h, chunk.data(), available, &read, nullptr))
            return false;
        buffer_ += chunk.left(int(read));
    }
    for (const auto &m : discord::decode(buffer_)) {
        if (m.op == discord::Close)
            return false; // unknown application id or Discord shutting down
        if (m.op == discord::Ping)
            write(discord::Pong, m.body);
        else if (m.op == discord::Frame && m.body["evt"].toString() == "READY")
            state_ = State::Ready;
    }
    return pipe_ != nullptr;
}
void DiscordPresence::show(const QString &game) {
    if (!configured())
        return;
    if (game != game_ || !since_) {
        game_ = game;
        since_ = QDateTime::currentSecsSinceEpoch();
        shown_ = false;
    }
    if (state_ == State::Closed && !open())
        return;
    if (!readAvailable()) {
        close();
        return;
    }
    if (state_ != State::Ready || shown_)
        return;
    const auto body = discord::setActivity(qint64(GetCurrentProcessId()), discord::activity(game_, since_),
                                           QString::number(++nonce_));
    shown_ = write(discord::Frame, body);
}
void DiscordPresence::clear() {
    if (state_ == State::Ready && shown_)
        write(discord::Frame, discord::setActivity(qint64(GetCurrentProcessId()), {}, QString::number(++nonce_)));
    close();
    since_ = 0;
    game_.clear();
    retry_.invalidate();
}
} // namespace cf

#include "ToggleHotkey.h"
#include "GlobalHotkeys.h"
#include <QCoreApplication>
#include <windows.h>
namespace cf {
ToggleHotkey::ToggleHotkey(QObject *parent) : QObject(parent) {
    QCoreApplication::instance()->installNativeEventFilter(this);
}
ToggleHotkey::~ToggleHotkey() {
    release();
    QCoreApplication::instance()->removeNativeEventFilter(this);
}
void ToggleHotkey::release() {
    if (active_)
        UnregisterHotKey(nullptr, kId);
    active_ = false;
}
bool ToggleHotkey::set(int code) {
    release();
    if (!code)
        return true;
    active_ = hotkey::valid(code) &&
              RegisterHotKey(nullptr, kId, UINT(hotkey::mods(code)) | MOD_NOREPEAT, UINT(hotkey::vk(code)));
    return active_;
}
bool ToggleHotkey::nativeEventFilter(const QByteArray &, void *message, qintptr *) {
    const auto *m = static_cast<MSG *>(message);
    if (m->message != WM_HOTKEY || m->wParam != kId)
        return false;
    emit pressed();
    return true;
}
} // namespace cf

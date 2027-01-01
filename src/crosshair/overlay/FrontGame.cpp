#include "FrontGame.h"
#include "platform/WindowCatalog.h"
#include <windows.h>
namespace cf {
FrontWindow frontWindow() {
    const HWND window = GetForegroundWindow();
    DWORD pid = 0;
    if (!window || !GetWindowThreadProcessId(window, &pid) || pid == GetCurrentProcessId() ||
        IsIconic(window))
        return {};
    RECT inside{};
    POINT corner{0, 0};
    if (!GetClientRect(window, &inside) || !ClientToScreen(window, &corner))
        return {};
    const QRect area(corner.x, corner.y, inside.right, inside.bottom);
    MONITORINFO screen{};
    screen.cbSize = sizeof(screen);
    const bool fullscreen =
        GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &screen) &&
        area.contains(QRect(QPoint(screen.rcMonitor.left, screen.rcMonitor.top),
                            QPoint(screen.rcMonitor.right - 1, screen.rcMonitor.bottom - 1)));
    return {foregroundExecutable(), area, fullscreen, false};
}
QPoint mainScreenCentre() {
    return {GetSystemMetrics(SM_CXSCREEN) / 2, GetSystemMetrics(SM_CYSCREEN) / 2};
}
} // namespace cf

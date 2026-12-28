#include "ScreenLight.h"
#include <QFileInfo>
#include <vector>
#include <windows.h>
namespace cf {
namespace {
float whiteOf(const DISPLAYCONFIG_PATH_TARGET_INFO &target) {
    DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO color{};
    color.header = {DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO, sizeof(color), target.adapterId, target.id};
    if (DisplayConfigGetDeviceInfo(&color.header) != ERROR_SUCCESS || !color.advancedColorEnabled)
        return 0;
    DISPLAYCONFIG_SDR_WHITE_LEVEL white{};
    white.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SDR_WHITE_LEVEL, sizeof(white), target.adapterId, target.id};
    if (DisplayConfigGetDeviceInfo(&white.header) != ERROR_SUCCESS)
        return 0;
    return float(white.SDRWhiteLevel) / 1000.f * 80.f; // 1000 stands for 80 nits
}
// The first screen the given test accepts, among those in use.
template <typename Test> float whiteWhere(Test accepts) {
    UINT32 paths = 0, modes = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &paths, &modes) != ERROR_SUCCESS)
        return 0;
    std::vector<DISPLAYCONFIG_PATH_INFO> path(paths);
    std::vector<DISPLAYCONFIG_MODE_INFO> mode(modes);
    if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &paths, path.data(), &modes, mode.data(), nullptr) != ERROR_SUCCESS)
        return 0;
    path.resize(paths);
    for (const auto &p : path)
        if (accepts(p))
            return whiteOf(p.targetInfo);
    return 0;
}
float whiteOfMonitor(HMONITOR monitor) {
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, &info))
        return 0;
    return whiteWhere([&](const DISPLAYCONFIG_PATH_INFO &p) {
        DISPLAYCONFIG_SOURCE_DEVICE_NAME name{};
        name.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof(name), p.sourceInfo.adapterId, p.sourceInfo.id};
        return DisplayConfigGetDeviceInfo(&name.header) == ERROR_SUCCESS && !wcscmp(name.viewGdiDeviceName, info.szDevice);
    });
}
struct Search {
    QString executable;
    HWND found = nullptr;
};
BOOL CALLBACK visit(HWND window, LPARAM data) {
    auto &search = *reinterpret_cast<Search *>(data);
    if (!IsWindowVisible(window) || GetWindow(window, GW_OWNER))
        return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
        return TRUE;
    wchar_t path[MAX_PATH * 4];
    DWORD size = DWORD(std::size(path));
    if (QueryFullProcessImageNameW(process, 0, path, &size) &&
        QFileInfo(QString::fromWCharArray(path, size)).fileName().compare(search.executable, Qt::CaseInsensitive) == 0)
        search.found = window;
    CloseHandle(process);
    return !search.found;
}
} // namespace
float sdrWhiteNits(const QString &monitor) {
    if (monitor.isEmpty())
        return whiteOfMonitor(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY));
    return whiteWhere([&](const DISPLAYCONFIG_PATH_INFO &p) {
        DISPLAYCONFIG_TARGET_DEVICE_NAME name{};
        name.header = {DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME, sizeof(name), p.targetInfo.adapterId, p.targetInfo.id};
        return DisplayConfigGetDeviceInfo(&name.header) == ERROR_SUCCESS &&
               monitor.compare(QString::fromWCharArray(name.monitorDevicePath), Qt::CaseInsensitive) == 0;
    });
}
float sdrWhiteNitsOf(const QString &executable) {
    Search search{executable};
    if (!executable.isEmpty())
        EnumWindows(visit, reinterpret_cast<LPARAM>(&search));
    return search.found ? whiteOfMonitor(MonitorFromWindow(search.found, MONITOR_DEFAULTTONEAREST)) : sdrWhiteNits({});
}
} // namespace cf

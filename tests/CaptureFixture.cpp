#include <cwchar>
#include <string>
#include <vector>
#include <windows.h>
#include <shellapi.h>
// Without argument: a moving rectangle. With "seconds picture.bmp ..." pairs: a stand-in for a game,
// showing each picture for that long, one after the other, then starting again.
namespace {
struct Shot {
    ULONGLONG until; // ms since the start
    HBITMAP picture;
};
std::vector<Shot> shots;
ULONGLONG started = 0;
void paintShot(HDC dc) {
    const auto at = (GetTickCount64() - started) % shots.back().until;
    for (const auto &shot : shots) {
        if (at >= shot.until)
            continue;
        BITMAP info{};
        GetObjectW(shot.picture, sizeof info, &info);
        HDC memory = CreateCompatibleDC(dc);
        const auto previous = SelectObject(memory, shot.picture);
        BitBlt(dc, 0, 0, info.bmWidth, info.bmHeight, memory, 0, 0, SRCCOPY);
        SelectObject(memory, previous);
        DeleteDC(memory);
        return;
    }
}
void loadShots() {
    int count = 0;
    auto **args = CommandLineToArgvW(GetCommandLineW(), &count);
    for (int i = 1; args && i + 1 < count; i += 2)
        if (auto picture = static_cast<HBITMAP>(LoadImageW(nullptr, args[i + 1], IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION)))
            shots.push_back({(shots.empty() ? 0 : shots.back().until) + ULONGLONG(std::wcstod(args[i], nullptr) * 1000), picture});
    LocalFree(args);
    started = GetTickCount64();
}
} // namespace
LRESULT CALLBACK windowProc(HWND h, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_TIMER) {
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    if (message == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        if (!shots.empty()) {
            paintShot(dc);
            EndPaint(h, &ps);
            return 0;
        }
        RECT rect;
        GetClientRect(h, &rect);
        HBRUSH bg = CreateSolidBrush(RGB(32, 34, 60));
        FillRect(dc, &rect, bg);
        DeleteObject(bg);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(210, 215, 255));
        auto text = L"ClipForge live window capture validation";
        TextOutW(dc, 24, 30, text, int(wcslen(text)));
        int x = int(GetTickCount64() / 20 % 400);
        RECT moving{x, 100, x + 100, 240};
        HBRUSH b = CreateSolidBrush(RGB(130, 130, 255));
        FillRect(dc, &moving, b);
        DeleteObject(b);
        EndPaint(h, &ps);
        return 0;
    }
    if (message == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, message, w, l);
}
int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int) {
    loadShots();
    int width = 640, height = 360;
    if (!shots.empty()) {
        BITMAP info{};
        GetObjectW(shots[0].picture, sizeof info, &info);
        width = info.bmWidth;
        height = info.bmHeight;
        RECT outer{0, 0, width, height};
        AdjustWindowRect(&outer, WS_OVERLAPPEDWINDOW, FALSE);
        width = outer.right - outer.left;
        height = outer.bottom - outer.top;
    }
    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"ClipForgeFixture";
    RegisterClassW(&wc);
    auto h =
        CreateWindowExW(WS_EX_NOACTIVATE, wc.lpszClassName, L"ClipForge Capture Fixture", WS_OVERLAPPEDWINDOW,
                        -8000, -8000, width, height, nullptr, nullptr, instance, nullptr);
    // Windows does not draw what is outside every screen: the window is shown behind the others.
    SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
    ShowWindow(h, SW_SHOWNOACTIVATE);
    SetTimer(h, 1, 33, nullptr);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return 0;
}

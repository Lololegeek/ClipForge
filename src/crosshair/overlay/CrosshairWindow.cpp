#include "CrosshairWindow.h"
#include <windows.h>
namespace cf {
namespace {
constexpr wchar_t kClass[] = L"ClipForgeCrosshair";
constexpr UINT kStay = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE;
bool registered() {
    static const bool done = [] {
        WNDCLASSEXW c{};
        c.cbSize = sizeof(c);
        c.lpfnWndProc = DefWindowProcW;
        c.hInstance = GetModuleHandleW(nullptr);
        c.lpszClassName = kClass;
        return RegisterClassExW(&c) != 0;
    }();
    return done;
}
// Gives the pixels to Windows, which keeps them: nothing has to be painted again afterwards.
bool upload(HWND window, const QImage &picture, POINT at) {
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = picture.width();
    info.bmiHeader.biHeight = -picture.height(); // first row at the top
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *pixels = nullptr;
    HBITMAP bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bitmap)
        return false;
    memcpy(pixels, picture.constBits(),
           size_t(picture.sizeInBytes())); // 32 bits a pixel: no padding on either side
    HDC dc = CreateCompatibleDC(nullptr);
    HGDIOBJ before = SelectObject(dc, bitmap);
    SIZE size{picture.width(), picture.height()};
    POINT origin{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    const bool ok = UpdateLayeredWindow(window, nullptr, &at, &size, dc, &origin, 0, &blend, ULW_ALPHA);
    SelectObject(dc, before);
    DeleteDC(dc);
    DeleteObject(bitmap);
    return ok;
}
} // namespace
CrosshairWindow::~CrosshairWindow() {
    close();
}
bool CrosshairWindow::show(const QImage &source, QPoint centre) {
    if (source.isNull()) {
        close();
        return true;
    }
    if (!window_ && registered())
        window_ = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass,
            L"ClipForge", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!window_)
        return false;
    const QImage picture = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const bool ok =
        upload(window_, picture, {centre.x() - picture.width() / 2, centre.y() - picture.height() / 2});
    if (!veiled_)
        ShowWindow(window_, SW_SHOWNOACTIVATE);
    raise();
    return ok;
}
void CrosshairWindow::raise() {
    if (window_)
        SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0, kStay);
}
void CrosshairWindow::setVeiled(bool on) {
    if (veiled_ == on)
        return;
    veiled_ = on;
    if (window_)
        ShowWindow(window_, on ? SW_HIDE : SW_SHOWNOACTIVATE);
}
void CrosshairWindow::close() {
    if (window_)
        DestroyWindow(window_);
    window_ = nullptr;
    veiled_ = false;
}
} // namespace cf

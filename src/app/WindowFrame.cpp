#include "WindowFrame.h"
#include <QCoreApplication>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtGui/qpa/qplatformwindow_p.h>
#include <algorithm>
#include <windows.h>
#include <windowsx.h>
namespace cf {
namespace {
enum class Under { Nothing, Control, Cover };
// What the pointer would press. An item as wide as the window (dimmed background of a dialog, first-launch
// screen) is no control: the window can still be moved from there.
Under under(QQuickItem *item, QPointF scene, double windowWidth) {
    if (!item->isVisible() || !item->isEnabled())
        return Under::Nothing;
    const bool inside = item->contains(item->mapFromScene(scene));
    if (!inside && item->clip())
        return Under::Nothing;
    auto children = item->childItems();
    std::stable_sort(children.begin(), children.end(), [](auto *a, auto *b) { return a->z() < b->z(); });
    for (auto it = children.crbegin(); it != children.crend(); ++it)
        if (const auto found = under(*it, scene, windowWidth); found != Under::Nothing)
            return found;
    // A plain text says it takes the left button, for the links it could hold.
    if (!inside || item->acceptedMouseButtons() == Qt::NoButton || item->inherits("QQuickText"))
        return Under::Nothing;
    return item->width() >= windowWidth ? Under::Cover : Under::Control;
}
WindowFrame::Button buttonOf(WPARAM hit) {
    return hit == HTMINBUTTON   ? WindowFrame::Minimize
           : hit == HTMAXBUTTON ? WindowFrame::Maximize
           : hit == HTCLOSE     ? WindowFrame::Close
                                : WindowFrame::None;
}
} // namespace
WindowFrame::WindowFrame(QObject *parent) : QObject(parent) {
    QCoreApplication::instance()->installNativeEventFilter(this);
}
WindowFrame::~WindowFrame() {
    QCoreApplication::instance()->removeNativeEventFilter(this);
}
void WindowFrame::attach(QQuickWindow *window) {
    window_ = window;
    window->create();
    connect(window, &QWindow::visibilityChanged, this, &WindowFrame::measure);
    connect(window, &QWindow::screenChanged, this, &WindowFrame::measure);
    connect(window, &QWindow::yChanged, this, &WindowFrame::measure);
    connect(window, &QWindow::heightChanged, this, &WindowFrame::measure);
    const QSize size = window->size();
    measure();
    window->resize(size);
}
// The real frame stays (shadow, rounded corners, resizing from the edges): only its title bar is covered.
void WindowFrame::measure() {
    if (!window_ || !window_->handle())
        return;
    const auto hwnd = reinterpret_cast<HWND>(window_->winId());
    // Not the style of the moment: it changes on the way to full screen and back, the covered height must not.
    const UINT dpi = GetDpiForWindow(hwnd);
    RECT whole{}, edge{};
    AdjustWindowRectExForDpi(&whole, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi);
    AdjustWindowRectExForDpi(&edge, WS_OVERLAPPEDWINDOW & ~WS_CAPTION, FALSE, 0, dpi);
    border_ = -edge.top;
    if (caption_ != -whole.top) {
        caption_ = -whole.top;
        if (auto *native = window_->nativeInterface<QNativeInterface::Private::QWindowsWindow>())
            native->setCustomMargins(QMargins(0, -caption_, 0, 0));
    }
    const auto state = window_->visibility();
    double inset = 0;
    if (state == QWindow::Maximized || state == QWindow::FullScreen) {
        POINT top{};
        MONITORINFO monitor{sizeof(monitor)};
        ClientToScreen(hwnd, &top);
        GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);
        const auto visible = state == QWindow::FullScreen ? monitor.rcMonitor.top : monitor.rcWork.top;
        inset = std::max(0L, visible - top.y) / window_->devicePixelRatio();
    }
    if (inset == inset_)
        return;
    inset_ = inset;
    emit changed();
}
void WindowFrame::setButtons(Button hovered, Button pressed) {
    if (hovered == hovered_ && pressed == pressed_)
        return;
    hovered_ = hovered;
    pressed_ = pressed;
    emit changed();
}
void WindowFrame::run(Button button) {
    if (!window_ || button == None)
        return;
    const WPARAM command = button == Minimize                                  ? SC_MINIMIZE
                           : button == Close                                   ? SC_CLOSE
                           : window_->visibility() == QWindow::Maximized ? SC_RESTORE
                                                                               : SC_MAXIMIZE;
    PostMessageW(reinterpret_cast<HWND>(window_->winId()), WM_SYSCOMMAND, command, 0);
}
qintptr WindowFrame::hitTest(int screenX, int screenY) const {
    const auto hwnd = reinterpret_cast<HWND>(window_->winId());
    POINT p{screenX, screenY};
    RECT client;
    ScreenToClient(hwnd, &p);
    GetClientRect(hwnd, &client);
    if (!PtInRect(&client, p))
        return HTNOWHERE; // the other edges are still those of Windows
    const double ratio = window_->devicePixelRatio();
    const QPointF at(p.x / ratio, p.y / ratio);
    const int button = int((window_->width() - at.x()) / buttonWidth()); // from the right
    const bool title = at.y() < inset_ + height_;
    if (window_->visibility() != QWindow::Maximized && p.y < (title && button < 3 ? border_ / 3 : border_))
        return p.x < border_ ? HTTOPLEFT : p.x >= client.right - border_ ? HTTOPRIGHT : HTTOP;
    if (!title)
        return HTCLIENT;
    if (button < 3)
        return button == 0 ? HTCLOSE : button == 1 ? HTMAXBUTTON : HTMINBUTTON;
    return under(window_->contentItem(), at, window_->width()) == Under::Control ? HTCLIENT : HTCAPTION;
}
bool WindowFrame::nativeEventFilter(const QByteArray &, void *message, qintptr *result) {
    // The mouse messages come from the queue: dropping them is enough, and Qt gives no `result` to fill.
    const auto *m = static_cast<MSG *>(message);
    if (!window_ || !window_->handle() || m->hwnd != reinterpret_cast<HWND>(window_->winId()) || window_->visibility() == QWindow::FullScreen)
        return false;
    switch (m->message) {
    case WM_NCHITTEST: {
        if (!result)
            return false;
        const auto hit = hitTest(GET_X_LPARAM(m->lParam), GET_Y_LPARAM(m->lParam));
        if (hit == HTNOWHERE)
            return false;
        *result = hit;
        return true;
    }
    case WM_NCMOUSEMOVE: {
        const auto button = buttonOf(m->wParam);
        setButtons(button, button == pressed_ ? pressed_ : None);
        TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE | TME_NONCLIENT, m->hwnd, 0};
        TrackMouseEvent(&track);
        return false;
    }
    case WM_NCMOUSELEAVE:
    case WM_MOUSEMOVE:
        setButtons(None, None);
        return false;
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
        if (const auto button = buttonOf(m->wParam)) { // Windows would draw its own old buttons
            setButtons(button, button);
            return true;
        }
        return false;
    case WM_NCLBUTTONUP:
        if (const auto button = buttonOf(m->wParam)) {
            const bool same = button == pressed_;
            setButtons(button, None);
            if (same)
                run(button);
            return true;
        }
        return false;
    }
    return false;
}
} // namespace cf

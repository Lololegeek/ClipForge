#pragma once
#include <QImage>
#include <QPoint>
struct HWND__;
namespace cf {
// An ordinary Windows window over the game: always on top, never focused, and clicks go through it. Nothing
// is loaded into the game and nothing of it is read. The window is not hidden from screen captures either: a
// full-screen capture shows the crosshair, a window or game capture does not. It only exists while a
// crosshair is shown.
class CrosshairWindow {
  public:
    CrosshairWindow() = default;
    ~CrosshairWindow();
    CrosshairWindow(const CrosshairWindow &) = delete;
    CrosshairWindow &operator=(const CrosshairWindow &) = delete;
    // Draws the picture with its middle on `centre` (real pixels). False if Windows refuses.
    bool show(const QImage &picture, QPoint centre);
    void raise();            // over a game that came in front, or that puts itself on top
    void setVeiled(bool on); // hidden for a moment, ready to come back at once
    void close();
    bool isOpen() const {
        return window_;
    }
    HWND__ *handle() const {
        return window_;
    }

  private:
    HWND__ *window_ = nullptr;
    bool veiled_ = false;
};
} // namespace cf

#pragma once
#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QPointer>
class QQuickItem;
class QQuickWindow;
namespace cf {
// ClipForge draws its own title bar, but Windows keeps running it: moving, snapping, the layouts shown over the
// maximize button, double click and the system menu all come from answering "what is under the pointer".
class WindowFrame : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
    // Height of the title bar, set by the interface in use.
    Q_PROPERTY(int height MEMBER height_ NOTIFY changed)
    // Top of the window that is outside the screen (maximized or full screen): nothing must be drawn there.
    Q_PROPERTY(double inset READ inset NOTIFY changed)
    Q_PROPERTY(int buttonWidth READ buttonWidth CONSTANT)
    Q_PROPERTY(Button hovered READ hovered NOTIFY changed)
    Q_PROPERTY(Button pressed READ pressed NOTIFY changed)
  public:
    enum Button { None, Minimize, Maximize, Close };
    Q_ENUM(Button)
    explicit WindowFrame(QObject *parent = nullptr);
    ~WindowFrame() override;
    void attach(QQuickWindow *window);
    Q_INVOKABLE void run(cf::WindowFrame::Button button);
    double inset() const {
        return inset_;
    }
    int buttonWidth() const {
        return 46;
    }
    Button hovered() const {
        return hovered_;
    }
    Button pressed() const {
        return pressed_;
    }
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *result) override;
  signals:
    void changed();

  private:
    void measure();
    void setButtons(Button hovered, Button pressed);
    qintptr hitTest(int screenX, int screenY) const;
    QPointer<QQuickWindow> window_;
    int height_ = 34, border_ = 0, caption_ = 0; // border_, caption_: physical pixels
    double inset_ = 0;
    Button hovered_ = None, pressed_ = None;
};
} // namespace cf

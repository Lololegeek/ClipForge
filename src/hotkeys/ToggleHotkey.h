#pragma once
#include <QAbstractNativeEventFilter>
#include <QObject>
namespace cf {
// One optional shortcut that works in every program, apart from those of the clips (GlobalHotkeys).
class ToggleHotkey : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
  public:
    explicit ToggleHotkey(QObject *parent = nullptr);
    ~ToggleHotkey();
    bool set(int code); // 0 = none. False when another program, or ClipForge itself, has it already
    bool nativeEventFilter(const QByteArray &, void *message, qintptr *) override;
  signals:
    void pressed();

  private:
    static constexpr int kId = 0xCF10;
    bool active_ = false;
    void release();
};
} // namespace cf

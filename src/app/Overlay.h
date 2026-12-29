#pragma once
#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>
namespace cf {
// Small click-through toast shown above borderless/windowed games for a few seconds.
class Overlay : public QWidget {
    Q_OBJECT
  public:
    enum Kind { Info, Progress, Success, Error };
    explicit Overlay(QWidget *parent = nullptr);
    void show(const QString &title, const QString &subtitle = {}, Kind kind = Info);

  protected:
    void paintEvent(QPaintEvent *) override;

  private:
    QString title_, subtitle_;
    Kind kind_ = Info;
    QTimer hide_, spin_, fade_;
    QElapsedTimer clock_, fadeClock_;
    double fadeFrom_ = 0, fadeTo_ = 0;
    int fadeTime_ = 0;
    // On its own clock: Qt's animations follow the frames of the main window, which nearly stop behind a game.
    void fade(double to, int ms);
    void fadeStep();
    void place();
    void dismiss();
};
} // namespace cf

#include "UiScript.h"
#include <QApplication>
#include <QFile>
#include <QKeySequence>
#include <QMouseEvent>
#include <QQmlContext>
#include <QQmlExpression>
#include <QQuickWindow>
#include <QTimer>
#include <QWheelEvent>
#include <memory>
// Exported by Qt Gui for Qt Test: goes through the shortcuts like a real key, unlike an event sent to the window.
QT_BEGIN_NAMESPACE
Q_GUI_EXPORT void qt_handleKeyEvent(QWindow *window, QEvent::Type t, int k, Qt::KeyboardModifiers mods,
                                    const QString &text = QString(), bool autorep = false, ushort count = 1);
QT_END_NAMESPACE
namespace {
void mouse(QQuickWindow *w, QEvent::Type type, QPointF at, Qt::MouseButton button, Qt::MouseButtons held) {
    QMouseEvent e(type, at, w->mapToGlobal(at), button, held, Qt::NoModifier);
    QCoreApplication::sendEvent(w, &e);
}
void click(QQuickWindow *w, QPointF at) {
    mouse(w, QEvent::MouseMove, at, Qt::NoButton, Qt::NoButton);
    mouse(w, QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
    mouse(w, QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
}
void key(QQuickWindow *w, int code, Qt::KeyboardModifiers mods, const QString &text) {
    for (auto type : {QEvent::KeyPress, QEvent::KeyRelease})
        qt_handleKeyEvent(w, type, code, mods, text);
}
void evaluate(QObject *scope, const QString &code) {
    QQmlExpression expression(qmlContext(scope), scope, code);
    const auto result = expression.evaluate();
    qInfo().noquote() << "ui-script:" << code << "=>"
                      << (expression.hasError() ? "ERROR " + expression.error().toString() : result.toString());
}
void run(QQuickWindow *w, const QString &command, const QString &rest, const QString &shots) {
    const auto words = rest.split(' ', Qt::SkipEmptyParts);
    auto point = [&](int i) { return QPointF(words.value(i).toDouble(), words.value(i + 1).toDouble()); };
    if (command == "key") {
        const auto k = QKeySequence::fromString(rest)[0];
        key(w, k.key(), k.keyboardModifiers(), k.keyboardModifiers() ? QString() : k.key() < 0x80 ? QString(QChar(k.key())).toLower() : QString());
    } else if (command == "type") {
        for (QChar c : rest)
            key(w, c.toUpper().unicode(), Qt::NoModifier, c);
    } else if (command == "move") {
        mouse(w, QEvent::MouseMove, point(0), Qt::NoButton, Qt::NoButton);
    } else if (command == "click") {
        click(w, point(0));
    } else if (command == "double") {
        click(w, point(0));
        mouse(w, QEvent::MouseButtonDblClick, point(0), Qt::LeftButton, Qt::LeftButton);
        mouse(w, QEvent::MouseButtonRelease, point(0), Qt::LeftButton, Qt::NoButton);
    } else if (command == "drag") {
        const auto from = point(0), to = point(2);
        mouse(w, QEvent::MouseMove, from, Qt::NoButton, Qt::NoButton);
        mouse(w, QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
        for (int i = 1; i <= 12; ++i)
            mouse(w, QEvent::MouseMove, from + (to - from) * i / 12.0, Qt::NoButton, Qt::LeftButton);
        mouse(w, QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    } else if (command == "wheel") {
        QWheelEvent e(point(0), w->mapToGlobal(point(0)), {}, QPoint(0, words.value(2).toInt()), Qt::NoButton,
                      Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(w, &e);
    } else if (command == "eval") {
        evaluate(w, rest);
    } else if (command == "on") { // on <objectName> <expression>: evaluated inside that item
        if (auto *item = w->findChild<QObject *>(words.value(0)))
            evaluate(item, rest.section(' ', 1));
        else
            qInfo().noquote() << "ui-script:" << rest << "=> ERROR no such item";
    } else if (command == "shot") {
        w->grabWindow().save(shots + "/" + rest + ".png");
    } else if (command == "quit") {
        QApplication::quit();
    } else {
        qWarning().noquote() << "ui-script: unknown command" << command;
    }
}
// Each delay starts once the previous step is done: a slow moment makes the script longer, never out of order.
void next(QQuickWindow *window, const std::shared_ptr<QStringList> &steps, const QString &shots) {
    if (steps->isEmpty())
        return;
    const QString line = steps->takeFirst();
    QTimer::singleShot(line.section(' ', 0, 0).toInt(), Qt::PreciseTimer, window, [window, steps, shots, line] {
        run(window, line.section(' ', 1, 1), line.section(' ', 2), shots);
        next(window, steps, shots);
    });
}
} // namespace
bool cf::playUiScript(QQuickWindow *window, const QString &file, const QString &shots) {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    auto steps = std::make_shared<QStringList>();
    for (auto line : QString::fromUtf8(f.readAll()).split('\n')) {
        line = line.trimmed();
        if (!line.isEmpty() && !line.startsWith('#'))
            steps->append(line);
    }
    next(window, steps, shots);
    return true;
}

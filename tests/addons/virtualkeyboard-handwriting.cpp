#include <QCoreApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QPointF>
#include <QPointer>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QThread>
#include <QVirtualKeyboardAbstractInputMethod>
#include <QVirtualKeyboardTrace>

#include <memory>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.loadFromModule("QtQuick.VirtualKeyboard.Plugins.Example.HWR", "HandwritingInputMethod");
    std::unique_ptr<QObject> object(component.create());
    auto *method = qobject_cast<QVirtualKeyboardAbstractInputMethod *>(object.get());
    if (!method) {
        qCritical() << component.errors();
        return 1;
    }
    constexpr auto handwriting = QVirtualKeyboardInputEngine::PatternRecognitionMode::Handwriting;
    if (!method->patternRecognitionModes().contains(handwriting) ||
        !method->setInputMode("en_GB", QVirtualKeyboardInputEngine::InputMode::Latin))
        return 2;

    QPointer<QVirtualKeyboardTrace> canceled = method->traceBegin(1, handwriting, {{"dpi", 96}}, {});
    if (!canceled)
        return 3;
    canceled->addPoint({3, 3});
    canceled->setCanceled(true);
    if (!method->traceEnd(canceled) || canceled)
        return 4;

    QPointer<QVirtualKeyboardTrace> completed = method->traceBegin(2, handwriting, {{"dpi", 96}}, {});
    if (!completed)
        return 5;
    completed->addPoint({3, 3});
    completed->addPoint({7, 14});
    completed->addPoint({13, 5});
    if (completed->length() != 3)
        return 6;
    completed->setFinal(true);
    if (!method->traceEnd(completed))
        return 7;
    QElapsedTimer timer;
    timer.start();
    while (completed && timer.elapsed() < 5000) {
        app.processEvents();
        QThread::msleep(1);
    }
    if (completed)
        return 8;
    qInfo() << "Example handwriting plugin released canceled and completed traces";
    return 0;
}

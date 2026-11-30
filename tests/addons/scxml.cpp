#include <QBuffer>
#include <QCoreApplication>
#include <QScxmlStateMachine>
#include <QTimer>

#include <memory>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QBuffer source;
    source.setData(R"(<scxml xmlns="http://www.w3.org/2005/07/scxml" version="1.0" initial="start">
        <state id="start"><transition event="advance" target="done"/></state>
        <final id="done"/>
    </scxml>)");
    if (!source.open(QIODevice::ReadOnly))
        return 1;
    std::unique_ptr<QScxmlStateMachine> machine(QScxmlStateMachine::fromData(&source));
    if (!machine || !machine->parseErrors().isEmpty())
        return 2;
    QObject::connect(machine.get(), &QScxmlStateMachine::finished, &app,
                     [&] { app.exit(machine->isActive(QStringLiteral("done")) ? 0 : 3); });
    QTimer::singleShot(0, machine.get(), [&] { machine->submitEvent(QStringLiteral("advance")); });
    QTimer::singleShot(5000, &app, [&] { app.exit(4); });
    machine->start();
    return app.exec();
}

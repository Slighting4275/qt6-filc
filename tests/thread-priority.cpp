#include <QCoreApplication>
#include <QThread>

#include <cstdio>
#include <initializer_list>
#include <memory>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    for (const auto priority : {QThread::LowPriority, QThread::IdlePriority, QThread::InheritPriority}) {
        bool ran = false;
        const std::unique_ptr<QThread> worker(QThread::create([&] { ran = true; }));
        worker->start(priority);
        if (!worker->wait() || !ran)
            return 1;
    }
    std::puts("QThread workers ran with explicit and inherited priorities");
}

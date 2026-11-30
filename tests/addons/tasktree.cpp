#include <QCoreApplication>
#include <QTaskTree>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    using namespace QtTaskTree;
    int result = 0;
    const Group recipe{
        QSyncTask([&] { result = 21; }),
        QSyncTask([&] { result *= 2; }),
    };
    return QTaskTree::runBlocking(recipe) == DoneWith::Success && result == 42 ? 0 : 1;
}

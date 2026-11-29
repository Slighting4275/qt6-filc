#include <QVersionNumber>

#include <cstdio>
#include <utility>

int main()
{
    const QVersionNumber first(1, 3, 363);
    const QVersionNumber second(1, 3, 216);
    const QVersionNumber compact(1, 1);

    QVersionNumber original(first);
    QVersionNumber moved(std::move(original));
    if (moved != first || !original.isNull()) {
        std::fputs("Moving a heap-backed version lost its segments\n", stderr);
        return 1;
    }

    QVersionNumber replacement(second);
    moved = std::move(replacement);
    if (moved != second || replacement != first) {
        std::fputs("Move assignment between heap-backed versions lost segments\n", stderr);
        return 2;
    }

    QVersionNumber small(compact);
    moved = std::move(small);
    if (moved != compact || small != second) {
        std::fputs("Move assignment between inline and heap-backed versions lost segments\n", stderr);
        return 3;
    }

    moved = std::move(small);
    if (moved != second || small != compact) {
        std::fputs("Move assignment from a heap-backed version lost its segments\n", stderr);
        return 4;
    }
}

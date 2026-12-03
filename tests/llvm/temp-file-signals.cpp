#include "llvm/Support/Error.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/Signals.h"

#include <csignal>
#include <cstdio>
#include <string>

namespace {
volatile std::sig_atomic_t interrupted = 0;

void recordInterrupt()
{
    interrupted = 1;
}
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;

    const std::string model = std::string(argv[1]) + "/qdoc-%%%%%%.tmp";
    auto file = llvm::sys::fs::TempFile::create(model);
    if (!file) {
        std::fprintf(stderr, "%s\n", llvm::toString(file.takeError()).c_str());
        return 3;
    }
    const std::string name = file->TmpName;
    const bool created = llvm::sys::fs::exists(name);
    llvm::sys::SetInterruptFunction(recordInterrupt);
    const int raised = std::raise(SIGTERM);
    const bool cleanedUp = !llvm::sys::fs::exists(name);
    llvm::consumeError(file->discard());
    if (!created || raised != 0 || !interrupted || !cleanedUp) {
        std::fprintf(stderr, "SIGTERM did not clean up the registered temporary file\n");
        return 4;
    }
    return 0;
}

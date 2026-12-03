#ifndef __FILC__
#error Build this program with fil++.
#endif

#include "process.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <string_view>

namespace {

void writeVersionScript(const fs::path &source, const fs::path &destination)
{
    std::ifstream input(source);
    if (!input)
        throw std::runtime_error("Cannot read " + source.string());
    input.exceptions(std::ios::badbit);
    std::ofstream output(destination);
    output.exceptions(std::ios::failbit | std::ios::badbit);
    for (std::string line; std::getline(input, line);) {
        output << line << '\n';
        const auto indentation = line.find_first_not_of(" \t");
        if (indentation == line.npos)
            continue;
        const std::string_view symbol(line.data() + indentation, line.size() - indentation);
        if (symbol.starts_with("clang_")) {
            // Keep the Fil-C entry point in the same version as the Clang C API.
            output << std::string_view(line).substr(0, indentation) << "pizlonated_" << symbol << '\n';
        }
    }
    output.close();
}

} // namespace

int main(int argc, char *argv[])
{
    try {
        if (argc < 2)
            throw std::runtime_error("Expected the libclang link command");
        Args command(argv + 1, argv + argc);
        constexpr std::string_view prefix = "-Wl,--version-script,";
        const auto versionScript = std::ranges::find_if(command, [&](std::string_view argument) {
            return argument.starts_with(prefix) && fs::path(argument.substr(prefix.size())).filename() == "libclang.map";
        });
        if (versionScript == command.end())
            return run(command);

        const TemporaryDirectory scratch(env("TMPDIR", "/tmp"));
        const auto rewritten = scratch.path / "libclang.map";
        writeVersionScript(versionScript->substr(prefix.size()), rewritten);
        *versionScript = std::string(prefix) + rewritten.string();
        return run(command);
    } catch (const std::exception &error) {
        std::cerr << "link-libclang: " << error.what() << '\n';
        return 1;
    }
}

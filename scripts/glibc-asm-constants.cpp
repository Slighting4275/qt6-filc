#include "process.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <string_view>

#include <wordexp.h>

#ifndef __FILC__
#error Build this program with fil++.
#endif

namespace {

constexpr std::string_view marker = "qt_filc_asm_constant_";

std::string_view trim(std::string_view text)
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos)
        return {};
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

bool isIdentifier(std::string_view text)
{
    const auto letter = [](unsigned char character) {
        return std::isalpha(character) || character == '_';
    };
    return !text.empty() && letter(text.front()) &&
           std::all_of(text.begin(), text.end(), [&](unsigned char character) {
               return letter(character) || std::isdigit(character);
           });
}

Args compilerArguments(const std::string &command)
{
    wordexp_t words{};
    const int status = wordexp(command.c_str(), &words, WRDE_NOCMD | WRDE_UNDEF);
    if (status) {
        if (status == WRDE_NOSPACE)
            wordfree(&words);
        throw std::runtime_error("Invalid compiler arguments");
    }
    Args args;
    try {
        if (words.we_wordc)
            args.assign(words.we_wordv, words.we_wordv + words.we_wordc);
    } catch (...) {
        wordfree(&words);
        throw;
    }
    wordfree(&words);
    if (args.empty())
        throw std::runtime_error("Missing compiler");
    return args;
}

std::vector<std::string> writeConstants(const fs::path &symbols, const fs::path &source)
{
    std::ifstream input(symbols);
    std::ofstream output(source);
    if (!input || !output)
        throw std::runtime_error("Cannot open the constants input or compiler input");

    std::vector<std::string> names;
    std::string line;
    while (std::getline(input, line)) {
        const std::string_view item = trim(line);
        if (item.empty())
            continue;
        if (item.starts_with('#')) {
            output << item << '\n';
            continue;
        }
        const auto split = item.find_first_of(" \t");
        const std::string_view name = item.substr(0, split);
        if (name == "--")
            continue;
        if (!isIdentifier(name))
            throw std::runtime_error("Invalid constant name " + std::string(name));
        const auto expression = split == std::string_view::npos ? name : trim(item.substr(split));
        output << "enum { " << marker << names.size() << " = (long)(" << expression << ") };\n";
        names.emplace_back(name);
    }
    output.close();
    if (input.bad() || !output)
        throw std::runtime_error("Cannot prepare the compiler input");
    return names;
}

template <typename Integer>
Integer parseInteger(std::string_view text)
{
    Integer value{};
    const char *end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end)
        throw std::runtime_error("Invalid constant value from the compiler");
    return value;
}

void printHeader(const fs::path &ast, const std::vector<std::string> &names)
{
    std::ifstream input(ast);
    if (!input)
        throw std::runtime_error("Cannot read the compiler output");
    const std::string declaration = "Dumping " + std::string(marker);
    constexpr std::string_view valuePrefix = "value: Int ";
    std::map<std::string, int64_t> constants;
    size_t index = names.size();
    std::string line;
    while (std::getline(input, line)) {
        const std::string_view text(line);
        if (text.starts_with(declaration) && text.ends_with(':')) {
            if (index != names.size())
                throw std::runtime_error("Missing value for " + names[index]);
            index = parseInteger<size_t>(text.substr(declaration.size(),
                                                     text.size() - declaration.size() - 1));
            if (index >= names.size())
                throw std::runtime_error("Unexpected declaration from the compiler");
        } else if (index != names.size()) {
            const auto offset = text.find(valuePrefix);
            if (offset == std::string_view::npos)
                continue;
            const auto value = parseInteger<int64_t>(trim(text.substr(offset + valuePrefix.size())));
            const auto [existing, inserted] = constants.emplace(names[index], value);
            if (!inserted && existing->second != value)
                throw std::runtime_error("Conflicting values for " + names[index]);
            index = names.size();
        }
    }
    if (input.bad() || index != names.size())
        throw std::runtime_error("Incomplete compiler output");
    for (const auto &[name, value] : constants)
        std::cout << "#define " << name << ' ' << value << '\n';
    if (!std::cout)
        throw std::runtime_error("Cannot write the constants header");
}

std::vector<uint32_t> readTranslitString(std::string_view &line, bool source)
{
    if (!line.starts_with('"'))
        throw std::runtime_error("Expected a quoted string");
    line.remove_prefix(1);
    std::vector<uint32_t> values;
    while (!line.empty() && line.front() != '"') {
        const auto character = static_cast<unsigned char>(line.front());
        line.remove_prefix(1);
        if (character >= 128 || character == 0)
            throw std::runtime_error("Expected an ASCII character or escape");
        if (character != '\\') {
            values.push_back(character);
            continue;
        }
        if (source && line.starts_with('x')) {
            line.remove_prefix(1);
            uint32_t value{};
            const auto result = std::from_chars(line.data(), line.data() + line.size(), value, 16);
            if (result.ec != std::errc{} || value == 0 || value > 0x10ffff)
                throw std::runtime_error("Invalid hexadecimal code point");
            line.remove_prefix(result.ptr - line.data());
            values.push_back(value);
        } else if (!source && (line.starts_with('\\') || line.starts_with('"'))) {
            values.push_back(static_cast<unsigned char>(line.front()));
            line.remove_prefix(1);
        } else {
            throw std::runtime_error("Invalid escape");
        }
    }
    if (line.empty())
        throw std::runtime_error("Unterminated quoted string");
    line.remove_prefix(1);
    return values;
}

void printTranslitArray(const char *type, const char *name, const std::vector<uint32_t> &values)
{
    std::cout << "static const " << type << ' ' << name << "[] = {";
    for (size_t index = 0; index < values.size(); ++index)
        std::cout << (index % 12 ? " " : "\n    ") << values[index] << ',';
    std::cout << "\n};\n";
}

void printTranslitHeader()
{
    std::vector<uint32_t> fromIndex, fromTable, toIndex, toTable, previous;
    std::string line;
    size_t lineNumber = 0;
    while (std::getline(std::cin, line)) {
        ++lineNumber;
        auto item = trim(line);
        if (item.empty() || item.starts_with('#'))
            continue;
        try {
            auto source = readTranslitString(item, true);
            const auto replacementText = trim(item);
            if (item.size() == replacementText.size())
                throw std::runtime_error("Expected whitespace between strings");
            item = replacementText;
            const auto replacement = readTranslitString(item, false);
            item = trim(item);
            if (!item.empty() && !item.starts_with('#'))
                throw std::runtime_error("Unexpected text after replacement");
            if (source.empty() || source <= previous)
                throw std::runtime_error("Source code points are empty or out of order");
            if (fromTable.size() > UINT32_MAX || toTable.size() > UINT32_MAX)
                throw std::runtime_error("Transliteration offset exceeds uint32_t");

            fromIndex.push_back(static_cast<uint32_t>(fromTable.size()));
            fromTable.insert(fromTable.end(), source.begin(), source.end());
            fromTable.push_back(0);
            toIndex.push_back(static_cast<uint32_t>(toTable.size()));
            toTable.insert(toTable.end(), replacement.begin(), replacement.end());
            toTable.insert(toTable.end(), {0, 0});
            previous = std::move(source);
        } catch (const std::runtime_error &error) {
            throw std::runtime_error("Transliteration line " + std::to_string(lineNumber) +
                                     ": " + error.what());
        }
    }
    if (std::cin.bad() || fromIndex.empty())
        throw std::runtime_error("Missing or unreadable transliteration table");
    std::cout << "#include <stddef.h>\n#include <stdint.h>\n#define NTRANSLIT "
              << fromIndex.size() << '\n';
    printTranslitArray("uint32_t", "translit_from_idx", fromIndex);
    printTranslitArray("wchar_t", "translit_from_tbl", fromTable);
    printTranslitArray("uint32_t", "translit_to_idx", toIndex);
    printTranslitArray("wchar_t", "translit_to_tbl", toTable);
    if (!std::cout.flush())
        throw std::runtime_error("Cannot write the transliteration header");
}

} // namespace

int main(int argc, char **argv)
{
    try {
        int first = 1;
        if (argc == 2 && fs::path(argv[first]).filename() == "gen-translit.py") {
            printTranslitHeader();
            return 0;
        }
        if (argc == 4 && fs::path(argv[first]).filename() == "gen-as-const.py")
            ++first;
        constexpr std::string_view cc = "--cc=";
        if (argc != first + 2 || !std::string_view(argv[first]).starts_with(cc))
            throw std::runtime_error("Usage: glibc-asm-constants --cc='filcc [flags]' symbols.sym");

        auto args = compilerArguments(argv[first] + cc.size());
        args.insert(args.end(), {"-fsyntax-only", "-Xclang", "-ast-dump",
                                 "-Xclang", "-ast-dump-filter", "-Xclang", std::string(marker),
                                 "-x", "c", "-"});
        TemporaryDirectory temporary(fs::temp_directory_path());
        const auto source = temporary.path / "constants.c";
        const auto ast = temporary.path / "constants.ast";
        const auto names = writeConstants(argv[first + 1], source);
        const int status = run(args, {}, ast, false, source);
        if (status)
            return status;
        printHeader(ast, names);
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

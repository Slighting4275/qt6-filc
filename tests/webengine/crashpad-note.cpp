#include "client/crashpad_info.h"
#include "util/misc/elf_note_types.h"

#include <elf.h>

#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {

void require(bool condition, const char *message)
{
    if (!condition)
        throw std::runtime_error(message);
}

template <typename T>
T readAt(std::ifstream &input, uint64_t offset)
{
    T value{};
    input.seekg(offset);
    input.read(reinterpret_cast<char *>(&value), sizeof(value));
    return value;
}

std::string readStringTable(std::ifstream &input, const Elf64_Shdr &section)
{
    require(section.sh_type == SHT_STRTAB, "Expected an ELF string table");
    std::string strings(section.sh_size, '\0');
    input.seekg(section.sh_offset);
    input.read(strings.data(), strings.size());
    return strings;
}

std::string_view nameAt(const std::string &table, size_t index)
{
    const auto end = table.find('\0', index);
    require(end != std::string::npos, "Unterminated ELF name");
    return std::string_view(table).substr(index, end - index);
}

void checkNote()
{
    std::ifstream input("/proc/self/exe", std::ios::binary);
    input.exceptions(std::ios::badbit | std::ios::failbit);
    const auto header = readAt<Elf64_Ehdr>(input, 0);
    require(std::memcmp(header.e_ident, ELFMAG, SELFMAG) == 0 &&
            header.e_ident[EI_CLASS] == ELFCLASS64 && header.e_machine == EM_X86_64 &&
            header.e_shentsize == sizeof(Elf64_Shdr), "Expected a linked x86-64 ELF image");

    std::vector<Elf64_Shdr> sections;
    for (size_t index = 0; index < header.e_shnum; ++index)
        sections.push_back(readAt<Elf64_Shdr>(input, header.e_shoff + index * header.e_shentsize));
    const auto sectionNames = readStringTable(input, sections.at(header.e_shstrndx));
    const Elf64_Shdr *note = nullptr;
    const Elf64_Shdr *symbols = nullptr;
    for (const auto &section : sections) {
        if (section.sh_type == SHT_NOTE &&
            nameAt(sectionNames, section.sh_name) == ".note.crashpad.info") {
            note = &section;
        }
        if (section.sh_type == SHT_SYMTAB)
            symbols = &section;
    }
    require(note && symbols && symbols->sh_entsize == sizeof(Elf64_Sym), "Missing note or symbols");
    require(note->sh_flags == SHF_ALLOC && note->sh_addralign == 4, "Expected an allocated read-only note");
    constexpr std::array owner = std::to_array(CRASHPAD_ELF_NOTE_NAME);
    const auto metadata = readAt<Elf64_Nhdr>(input, note->sh_offset);
    require(metadata.n_namesz == owner.size() && metadata.n_descsz == sizeof(int64_t) &&
            metadata.n_type == CRASHPAD_ELF_NOTE_TYPE_CRASHPAD_INFO, "Unexpected Crashpad note metadata");
    require(readAt<decltype(std::to_array(CRASHPAD_ELF_NOTE_NAME))>(
                input, note->sh_offset + sizeof(metadata)) == owner, "Unexpected Crashpad note owner");
    const auto descriptorOffset = sizeof(metadata) + ((owner.size() + 3) & ~size_t(3));
    require(note->sh_size == descriptorOffset + sizeof(int64_t), "Unexpected Crashpad note size");
    const auto distance = readAt<int64_t>(input, note->sh_offset + descriptorOffset);
    const auto address = note->sh_addr + descriptorOffset + distance;
    const auto symbolNames = readStringTable(input, sections.at(symbols->sh_link));
    for (uint64_t offset = 0; offset < symbols->sh_size; offset += symbols->sh_entsize) {
        const auto symbol = readAt<Elf64_Sym>(input, symbols->sh_offset + offset);
        if (nameAt(symbolNames, symbol.st_name) == "_ZN8crashpad15g_crashpad_infoE") {
            require(symbol.st_value == address && symbol.st_shndx != SHN_UNDEF &&
                    ELF64_ST_VISIBILITY(symbol.st_other) == STV_HIDDEN,
                    "The note must resolve to the hidden CrashpadInfo payload");
            return;
        }
    }
    throw std::runtime_error("Missing CrashpadInfo data symbol");
}

} // namespace

int main()
{
    try {
        const auto *info = crashpad::CrashpadInfo::GetCrashpadInfo();
        uint32_t signature = 0;
        std::memcpy(&signature, info, sizeof(signature));
        require(signature == crashpad::CrashpadInfo::kSignature, "The API must return initialized data");
        checkNote();
        std::cout << "CrashpadInfo and the linked ELF note passed\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

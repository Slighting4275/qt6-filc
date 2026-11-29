#define _GNU_SOURCE

#ifndef __FILC__
#error Build this program with filcc.
#endif

#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int run(char *const argv[])
{
    pid_t child;
    int error = posix_spawnp(&child, argv[0], NULL, NULL, argv, environ);
    if (error) {
        fprintf(stderr, "%s: %s\n", argv[0], strerror(error));
        return 127;
    }

    int status;
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return 1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

static uint32_t read_le32(const unsigned char *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 |
           (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

static const unsigned char *find_payload(const unsigned char *data, size_t length,
                                         size_t *payload_size)
{
    static const unsigned char elf_header[] = {0x7f, 'E', 'L', 'F', 2, 1};
    static const char note_section[] = ".note.qt.metadata";
    static const char legacy_section[] = ".qtmetadata";
    static const char note_name[] = "qt-project!";
    const size_t note_header_size = 3 * sizeof(uint32_t);

    if (length < sizeof(elf_header) || memcmp(data, elf_header, sizeof(elf_header)) ||
        memmem(data, length, note_section, sizeof(note_section)) ||
        memmem(data, length, legacy_section, sizeof(legacy_section)))
        return NULL;

    const unsigned char *cursor = data;
    const unsigned char *end = data + length;
    while (end - cursor >= (ptrdiff_t)sizeof(note_name)) {
        const unsigned char *name = memmem(cursor, end - cursor, note_name, sizeof(note_name));
        if (!name)
            break;
        cursor = name + sizeof(note_name);
        size_t name_offset = name - data;
        if (name_offset < note_header_size || (name_offset - note_header_size) % 8)
            continue;

        const unsigned char *header = name - note_header_size;
        uint32_t size = read_le32(header + sizeof(uint32_t));
        if (read_le32(header) == sizeof(note_name) && read_le32(header + 8) == 0x74510001 &&
            size >= 6 && size <= (size_t)(end - cursor) && cursor[0] == 1 && cursor[1] == 6) {
            *payload_size = size;
            return cursor;
        }
    }
    return NULL;
}

static int add_metadata(char *objcopy, char *plugin, const unsigned char *payload, size_t size)
{
    static const char prefix[] = "QTMETADATA !";
    const char *temp_directory = getenv("TMPDIR");
    if (!temp_directory || !temp_directory[0])
        temp_directory = "/tmp";

    char *section;
    if (asprintf(&section, ".qtmetadata=%s/filc-qtmetadata.XXXXXX", temp_directory) == -1) {
        perror("allocating metadata path");
        return 1;
    }
    char *path = section + sizeof(".qtmetadata=") - 1;
    int descriptor = mkstemp(path);
    if (descriptor == -1) {
        perror(path);
        free(section);
        return 1;
    }

    int result = 1;
    FILE *file = fdopen(descriptor, "wb");
    if (!file) {
        perror(path);
        close(descriptor);
    } else {
        int complete = fwrite(prefix, 1, sizeof(prefix) - 1, file) == sizeof(prefix) - 1 &&
                       fwrite(payload, 1, size, file) == size;
        if (fclose(file) != 0 || !complete) {
            perror(path);
        } else {
            char *args[] = {
                objcopy, "--add-section", section, "--set-section-flags",
                ".qtmetadata=readonly,contents", plugin, NULL
            };
            result = run(args);
        }
    }
    unlink(path);
    free(section);
    return result;
}

static int restore_metadata(char *objcopy, char *plugin)
{
    int descriptor = open(plugin, O_RDONLY | O_CLOEXEC);
    if (descriptor == -1) {
        perror(plugin);
        return 1;
    }

    struct stat info;
    if (fstat(descriptor, &info) == -1) {
        perror(plugin);
        close(descriptor);
        return 1;
    }
    if (info.st_size <= 0 || (uintmax_t)info.st_size > PTRDIFF_MAX) {
        close(descriptor);
        return 0;
    }

    size_t length = (size_t)info.st_size;
    void *data = mmap(NULL, length, PROT_READ, MAP_PRIVATE, descriptor, 0);
    close(descriptor);
    if (data == MAP_FAILED) {
        perror(plugin);
        return 1;
    }

    // Fil-C preserves the note's contents in a global object. Qt also accepts
    // these bytes in its read-only legacy metadata section.
    size_t size = 0;
    const unsigned char *payload = find_payload(data, length, &size);
    int result = payload ? add_metadata(objcopy, plugin, payload, size) : 0;
    munmap(data, length);
    return result;
}

int main(int argc, char *argv[])
{
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <objcopy> <link command> [arguments...]\n", argv[0]);
        return 2;
    }

    int result = run(argv + 2);
    if (result)
        return result;

    for (int i = 3; i + 1 < argc; ++i) {
        if (strcmp(argv[i], "-o"))
            continue;
        char *output = argv[i + 1];
        size_t length = strlen(output);
        if (length >= 3 && !strcmp(output + length - 3, ".so"))
            return restore_metadata(argv[1], output);
        break;
    }
    return 0;
}

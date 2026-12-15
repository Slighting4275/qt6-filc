#pragma once

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

namespace fs = std::filesystem;
using Args = std::vector<std::string>;

class TemporaryDirectory
{
public:
    explicit TemporaryDirectory(const fs::path &parent)
    {
        fs::create_directories(parent);
        auto pattern = (parent / ".qt-filc-XXXXXX").string();
        if (!mkdtemp(pattern.data()))
            throw std::system_error(errno, std::generic_category(), pattern);
        path = pattern;
    }

    ~TemporaryDirectory()
    {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }

    TemporaryDirectory(const TemporaryDirectory &) = delete;
    TemporaryDirectory &operator=(const TemporaryDirectory &) = delete;
    fs::path path;
};

inline std::string env(const char *name, std::string fallback = {})
{
    const char *value = std::getenv(name);
    return value && *value ? value : fallback;
}

inline void setEnv(const char *name, const std::string &value)
{
    if (setenv(name, value.c_str(), 1) == -1)
        throw std::system_error(errno, std::generic_category(), name);
}

inline void check(int error, const std::string &operation)
{
    if (error)
        throw std::system_error(error, std::generic_category(), operation);
}

inline int run(const Args &args, const fs::path &directory = {}, const fs::path &output = {},
               bool combineOutput = false, const fs::path &input = {})
{
    std::vector<char *> argv;
    for (const auto &arg : args)
        argv.push_back(const_cast<char *>(arg.c_str()));
    argv.push_back(nullptr);

    posix_spawn_file_actions_t actions;
    check(posix_spawn_file_actions_init(&actions), "posix_spawn_file_actions_init");
    int error = 0;
    if (!directory.empty())
        error = posix_spawn_file_actions_addchdir_np(&actions, directory.c_str());
    if (!error && !input.empty())
        error = posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, input.c_str(), O_RDONLY, 0);
    if (!error && !output.empty())
        error = posix_spawn_file_actions_addopen(
                &actions, 1, output.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (!error && combineOutput)
        error = posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);
    pid_t child = -1;
    if (!error)
        error = posix_spawnp(&child, argv[0], &actions, nullptr, argv.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    check(error, args.front());

    int status;
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR)
            check(errno, "waitpid");
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

inline void execute(const Args &args, const fs::path &directory = {}, const fs::path &output = {})
{
    int result = run(args, directory, output);
    if (result)
        throw std::runtime_error(args.front() + " exited with status " + std::to_string(result));
}

#pragma once

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

namespace webengine_smoke {

struct SandboxStatus {
  int no_new_privs = -1;
  int seccomp = -1;
  int seccomp_filters = -1;
  int pid_namespace_levels = 0;
};

inline SandboxStatus ReadSandboxStatus(const std::string& process) {
  std::ifstream status("/proc/" + process + "/status");
  SandboxStatus result;
  std::string line;
  while (std::getline(status, line)) {
    std::istringstream fields(line);
    std::string key;
    fields >> key;
    if (key == "NoNewPrivs:") {
      fields >> result.no_new_privs;
    } else if (key == "Seccomp:") {
      fields >> result.seccomp;
    } else if (key == "Seccomp_filters:") {
      fields >> result.seccomp_filters;
    } else if (key == "NSpid:") {
      int pid;
      while (fields >> pid) ++result.pid_namespace_levels;
    }
  }
  return result;
}

inline bool CheckRendererSandbox(const char* test, std::int64_t renderer_pid) {
  if (renderer_pid <= 0) {
    std::fprintf(stderr, "[%s] renderer sandbox FAIL missing renderer PID\n", test);
    return false;
  }
  const SandboxStatus browser = ReadSandboxStatus("self");
  const SandboxStatus renderer = ReadSandboxStatus(std::to_string(renderer_pid));
  constexpr int kSeccompFilterMode = 2;
  const bool isolated = browser.seccomp_filters >= 0 &&
                        browser.pid_namespace_levels > 0 &&
                        renderer.pid_namespace_levels > browser.pid_namespace_levels &&
                        renderer.no_new_privs == 1 &&
                        renderer.seccomp == kSeccompFilterMode &&
                        renderer.seccomp_filters > browser.seccomp_filters;
  std::fprintf(stderr,
               "[%s] renderer sandbox %s PID=%lld NSpid=%d/%d "
               "NoNewPrivs=%d Seccomp=%d filters=%d/%d\n",
               test, isolated ? "PASS" : "FAIL", static_cast<long long>(renderer_pid),
               renderer.pid_namespace_levels, browser.pid_namespace_levels,
               renderer.no_new_privs, renderer.seccomp, renderer.seccomp_filters,
               browser.seccomp_filters);
  return isolated;
}

}  // namespace webengine_smoke

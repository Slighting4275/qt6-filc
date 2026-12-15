// Runs V8's upstream JavaScript test suites (test/mjsunit and friends) on
// the Fil-C d8 and sorts each result into pass, fail, timeout, skip or
// Fil-C trap. Traps are grouped by the top of their Fil-C stack so each
// distinct memory-safety finding shows up once.
//
// Usage:
//   mjsunit-runner --d8 PATH --root V8_SRC_DIR --out DIR
//                  [--jobs N] [--timeout SECONDS] [--limit N] [--no-recurse]
//                  [--extra-flag FLAG]... [SUITE_DIR_OR_FILE]...
//
// SUITE_DIR_OR_FILE is relative to --root and defaults to test/mjsunit.
// Each test runs as:
//   d8 --jitless --no-wasm-trap-handler <extra flags> <// Flags: of the test>
//      test/mjsunit/mjsunit.js <// Files: of the test> <test>
// with the working directory set to --root, as V8's own runner does.
// Results go to DIR/results.txt (one line per test), DIR/traps.txt (traps
// grouped by signature), DIR/summary.txt and DIR/logs/<test>.log for every
// test that did not pass.

#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

struct Options {
  std::string d8;
  fs::path root;
  fs::path out;
  int jobs = 4;
  int timeout_s = 120;
  size_t limit = 0;
  bool recurse = true;
  std::vector<std::string> extra_flags;
  std::vector<std::string> suites;
};

struct Test {
  std::string rel;  // Path relative to root.
  std::vector<std::string> flags;
  std::vector<std::string> files;
  std::vector<std::string> env;  // NAME=VALUE
};

struct Running {
  pid_t pid;
  size_t index;
  timespec start;
  bool killed = false;
};

enum class Outcome { kPass, kFail, kTimeout, kTrap, kSkip };

const char* OutcomeName(Outcome o) {
  switch (o) {
    case Outcome::kPass: return "PASS";
    case Outcome::kFail: return "FAIL";
    case Outcome::kTimeout: return "TIMEOUT";
    case Outcome::kTrap: return "TRAP";
    case Outcome::kSkip: return "SKIP";
  }
  return "?";
}

[[noreturn]] void Usage() {
  std::fprintf(stderr,
               "usage: mjsunit-runner --d8 PATH --root V8_SRC_DIR --out DIR "
               "[--jobs N] [--timeout S] [--limit N] [--no-recurse] [--extra-flag F]... "
               "[SUITE_DIR_OR_FILE]...\n");
  std::exit(2);
}

Options ParseArgs(int argc, char** argv) {
  Options o;
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    auto next = [&]() -> std::string {
      if (i + 1 >= argc) Usage();
      return argv[++i];
    };
    if (a == "--d8") o.d8 = next();
    else if (a == "--root") o.root = next();
    else if (a == "--out") o.out = next();
    else if (a == "--jobs") o.jobs = std::atoi(next().c_str());
    else if (a == "--timeout") o.timeout_s = std::atoi(next().c_str());
    else if (a == "--limit") o.limit = std::strtoull(next().c_str(), nullptr, 10);
    else if (a == "--extra-flag") o.extra_flags.push_back(next());
    else if (a == "--no-recurse") o.recurse = false;
    else if (a.rfind("--", 0) == 0) Usage();
    else o.suites.push_back(a);
  }
  if (o.d8.empty() || o.root.empty() || o.out.empty() || o.jobs < 1 ||
      o.timeout_s < 1)
    Usage();
  if (o.suites.empty()) o.suites.push_back("test/mjsunit");
  o.d8 = fs::absolute(o.d8).string();
  o.root = fs::absolute(o.root);
  o.out = fs::absolute(o.out);
  return o;
}

std::vector<std::string> SplitWords(const std::string& s) {
  std::vector<std::string> words;
  std::istringstream in(s);
  std::string w;
  while (in >> w) words.push_back(w);
  return words;
}

std::vector<std::string> SplitFlags(const std::string& s) {
  std::vector<std::string> flags;
  std::string flag;
  char quote = '\0';
  bool in_flag = false;
  for (size_t i = 0; i < s.size(); ++i) {
    const char c = s[i];
    if (!quote && std::isspace(static_cast<unsigned char>(c))) {
      if (in_flag) flags.push_back(flag);
      flag.clear();
      in_flag = false;
      continue;
    }
    in_flag = true;
    if (quote && c == quote) {
      quote = '\0';
    } else if (!quote && (c == '\'' || c == '"')) {
      quote = c;
    } else if (c == '\\' && quote != '\'' && i + 1 < s.size() &&
               (!quote || s[i + 1] == '"' || s[i + 1] == '\\')) {
      flag += s[++i];
    } else {
      flag += c;
    }
  }
  if (in_flag) flags.push_back(flag);
  return flags;
}

// Reads the "// Flags:", "// Files:" and "// Environment Variables:" header
// lines, as V8's testrunner does.
Test ReadTest(const fs::path& root, const std::string& rel) {
  Test t;
  t.rel = rel;
  std::ifstream in(root / rel);
  std::string line;
  const std::string kFlags = "// Flags:";
  const std::string kFiles = "// Files:";
  const std::string kEnv = "// Environment Variables:";
  while (std::getline(in, line)) {
    const auto flags = line.find(kFlags);
    if (flags != std::string::npos) {
      for (auto& w : SplitFlags(line.substr(flags + kFlags.size())))
        t.flags.push_back(w);
      continue;
    }
    const auto files = line.find(kFiles);
    if (files != std::string::npos) {
      for (auto& w : SplitWords(line.substr(files + kFiles.size())))
        t.files.push_back(w);
      continue;
    }
    const auto env = line.find(kEnv);
    if (env != std::string::npos) {
      for (auto& w : SplitWords(line.substr(env + kEnv.size())))
        if (w.find('=') != std::string::npos) t.env.push_back(w);
    }
  }
  // d8 runs a .mjs file as a module by its extension.
  return t;
}

bool IsTestFile(const fs::path& p) {
  if (p.extension() != ".js" && p.extension() != ".mjs") return false;
  const std::string name = p.filename().string();
  if (name == "mjsunit.js" || name == "mjsunit_numfuzz.js") return false;
  // Modules that other tests import; V8's runner skips "-skip-" files.
  if (name.find("-skip-") != std::string::npos ||
      name.find("_skip_") != std::string::npos)
    return false;
  // Helpers loaded by other tests, not tests themselves.
  for (const auto& part : p) {
    const std::string s = part.string();
    if (s == "resources" || s == "tools") return false;
  }
  return true;
}

std::vector<std::string> CollectTests(const Options& o) {
  std::vector<std::string> rels;
  for (const auto& suite : o.suites) {
    const fs::path full = o.root / suite;
    if (fs::is_regular_file(full)) {
      rels.push_back(suite);
      continue;
    }
    if (!fs::is_directory(full)) {
      std::fprintf(stderr, "mjsunit-runner: no such suite %s\n", full.c_str());
      std::exit(2);
    }
    if (!o.recurse) {
      for (const auto& e : fs::directory_iterator(full)) {
        if (e.is_regular_file() && IsTestFile(e.path()))
          rels.push_back(fs::relative(e.path(), o.root).string());
      }
      continue;
    }
    for (const auto& e : fs::recursive_directory_iterator(full)) {
      if (e.is_regular_file() && IsTestFile(e.path()))
        rels.push_back(fs::relative(e.path(), o.root).string());
    }
  }
  std::sort(rels.begin(), rels.end());
  rels.erase(std::unique(rels.begin(), rels.end()), rels.end());
  if (o.limit && rels.size() > o.limit) rels.resize(o.limit);
  return rels;
}

std::string LogName(const std::string& rel) {
  std::string s = rel;
  std::replace(s.begin(), s.end(), '/', '_');
  return s + ".log";
}

double Seconds(const timespec& a, const timespec& b) {
  return double(b.tv_sec - a.tv_sec) + double(b.tv_nsec - a.tv_nsec) / 1e9;
}

pid_t Launch(const Options& o, const Test& t, const fs::path& log) {
  std::vector<std::string> args = {o.d8, "--jitless", "--no-wasm-trap-handler"};
  for (const auto& f : o.extra_flags) args.push_back(f);
  for (const auto& f : t.flags) args.push_back(f);
  args.push_back("test/mjsunit/mjsunit.js");
  for (const auto& f : t.files) args.push_back(f);
  args.push_back(t.rel);

  const pid_t pid = fork();
  if (pid < 0) {
    std::perror("fork");
    std::exit(1);
  }
  if (pid == 0) {
    setpgid(0, 0);  // So a timeout can kill d8 and anything it starts.
    if (chdir(o.root.c_str()) != 0) _exit(126);
    for (const auto& kv : t.env) {
      const auto eq = kv.find('=');
      setenv(kv.substr(0, eq).c_str(), kv.substr(eq + 1).c_str(), 1);
    }
    const int fd = open(log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) _exit(126);
    dup2(fd, 1);
    dup2(fd, 2);
    close(fd);
    const int null_in = open("/dev/null", O_RDONLY);
    if (null_in >= 0) dup2(null_in, 0);
    std::vector<char*> argv;
    for (auto& a : args) argv.push_back(a.data());
    argv.push_back(nullptr);
    execv(argv[0], argv.data());
    _exit(127);
  }
  setpgid(pid, pid);
  return pid;
}

std::string ReadFile(const fs::path& p) {
  std::ifstream in(p, std::ios::binary);
  std::ostringstream s;
  s << in.rdbuf();
  return s.str();
}

// The trap signature: the error line, without its addresses, plus the first
// three frames of the Fil-C stack.
std::string TrapSignature(const std::string& log) {
  size_t pos = log.find("filc safety error");
  if (pos == std::string::npos) pos = log.find("filc panic");
  if (pos == std::string::npos) pos = log.find("filc ");
  std::istringstream in(log.substr(pos));
  std::string line, sig;
  std::getline(in, line);
  const auto paren = line.find(" (ptr = ");
  if (paren != std::string::npos) line = line.substr(0, paren);
  sig = line;
  int frames = 0;
  while (frames < 3 && std::getline(in, line)) {
    const auto colon = line.find(": ");
    if (line.find("    (") != 0 || colon == std::string::npos) continue;
    sig += " | " + line.substr(colon + 2);
    ++frames;
  }
  return sig;
}

Outcome Classify(int status, bool killed, const std::string& log) {
  // A test that needs a JIT tier: V8 stops before running any JavaScript,
  // as V8's own runner does for the jitless variant.
  if (log.find("conflicts with explicit specification") != std::string::npos)
    return Outcome::kSkip;
  // Debug-only flags are read-only in a release V8; upstream skips these
  // tests on release builds too.
  if (log.find("Contradictory value for readonly flag") != std::string::npos)
    return Outcome::kSkip;
  if (log.find("filc safety error") != std::string::npos ||
      log.find("filc panic: thwarted") != std::string::npos)
    return Outcome::kTrap;
  // A V8 fatal error ends in abort(), which Fil-C reports as a user error.
  // That is V8 stopping itself, not a Fil-C check.
  if (log.find("# Fatal error in") != std::string::npos ||
      log.find("abort: ") != std::string::npos)
    return Outcome::kFail;
  if (log.find("filc panic") != std::string::npos ||
      log.find("filc user error") != std::string::npos)
    return Outcome::kTrap;
  if (killed) return Outcome::kTimeout;
  // Flags that a jitless d8 cannot honour, or features this build left out.
  if (log.find("Warning: unknown flag") != std::string::npos ||
      log.find("contradictory flag") != std::string::npos ||
      log.find("Contradictory flag") != std::string::npos)
    return Outcome::kSkip;
  if (WIFEXITED(status) && WEXITSTATUS(status) == 0) return Outcome::kPass;
  return Outcome::kFail;
}

}  // namespace

int main(int argc, char** argv) {
  const Options o = ParseArgs(argc, argv);
  fs::create_directories(o.out / "logs");
  signal(SIGPIPE, SIG_IGN);

  std::vector<Test> tests;
  for (const auto& rel : CollectTests(o)) tests.push_back(ReadTest(o.root, rel));
  std::fprintf(stderr, "mjsunit-runner: %zu tests, %d jobs, %d s timeout\n",
               tests.size(), o.jobs, o.timeout_s);

  std::FILE* results = std::fopen((o.out / "results.txt").c_str(), "w");
  if (!results) {
    std::perror("results.txt");
    return 1;
  }

  std::map<Outcome, size_t> counts;
  std::map<std::string, std::vector<std::string>> traps;
  std::vector<Running> running;
  size_t next = 0, done = 0;

  while (next < tests.size() || !running.empty()) {
    while (next < tests.size() && running.size() < size_t(o.jobs)) {
      Running r;
      r.index = next;
      r.pid = Launch(o, tests[next], o.out / "logs" / LogName(tests[next].rel));
      clock_gettime(CLOCK_MONOTONIC, &r.start);
      running.push_back(r);
      ++next;
    }

    int status = 0;
    const pid_t pid = waitpid(-1, &status, WNOHANG);
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (pid <= 0) {
      for (auto& r : running) {
        if (!r.killed && Seconds(r.start, now) > o.timeout_s) {
          kill(-r.pid, SIGKILL);
          r.killed = true;
        }
      }
      timespec pause = {0, 20 * 1000 * 1000};
      nanosleep(&pause, nullptr);
      continue;
    }

    auto it = std::find_if(running.begin(), running.end(),
                           [&](const Running& r) { return r.pid == pid; });
    if (it == running.end()) continue;
    const Running r = *it;
    running.erase(it);
    kill(-r.pid, SIGKILL);  // Anything left in the group.

    const Test& t = tests[r.index];
    const fs::path log = o.out / "logs" / LogName(t.rel);
    const std::string text = ReadFile(log);
    const Outcome outcome = Classify(status, r.killed, text);
    ++counts[outcome];
    ++done;

    std::string detail;
    if (outcome == Outcome::kTrap) {
      detail = TrapSignature(text);
      traps[detail].push_back(t.rel);
    } else if (WIFSIGNALED(status) && !r.killed) {
      detail = "signal " + std::to_string(WTERMSIG(status));
    } else if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
      detail = "exit " + std::to_string(WEXITSTATUS(status));
    }
    std::fprintf(results, "%-7s %6.1fs %s%s%s\n", OutcomeName(outcome),
                 Seconds(r.start, now), t.rel.c_str(), detail.empty() ? "" : "  ",
                 detail.c_str());
    std::fflush(results);
    if (outcome == Outcome::kPass) fs::remove(log);
    if (done % 100 == 0 || done == tests.size())
      std::fprintf(stderr,
                   "mjsunit-runner: %zu/%zu pass=%zu fail=%zu timeout=%zu "
                   "trap=%zu skip=%zu\n",
                   done, tests.size(), counts[Outcome::kPass],
                   counts[Outcome::kFail], counts[Outcome::kTimeout],
                   counts[Outcome::kTrap], counts[Outcome::kSkip]);
  }
  std::fclose(results);

  std::vector<std::pair<std::string, std::vector<std::string>>> sorted(
      traps.begin(), traps.end());
  std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
    return a.second.size() > b.second.size();
  });
  std::FILE* trap_file = std::fopen((o.out / "traps.txt").c_str(), "w");
  for (const auto& [sig, list] : sorted) {
    std::fprintf(trap_file, "%zu  %s\n", list.size(), sig.c_str());
    for (const auto& rel : list) std::fprintf(trap_file, "      %s\n", rel.c_str());
  }
  std::fclose(trap_file);

  std::FILE* summary = std::fopen((o.out / "summary.txt").c_str(), "w");
  for (std::FILE* f : {summary, stderr}) {
    std::fprintf(f,
                 "tests=%zu pass=%zu fail=%zu timeout=%zu trap=%zu skip=%zu "
                 "distinct_traps=%zu\n",
                 tests.size(), counts[Outcome::kPass], counts[Outcome::kFail],
                 counts[Outcome::kTimeout], counts[Outcome::kTrap],
                 counts[Outcome::kSkip], sorted.size());
  }
  std::fclose(summary);
  return counts[Outcome::kTrap] == 0 ? 0 : 4;
}

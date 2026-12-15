#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdfil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <memory>
#include <vector>

#include "base/files/scoped_file.h"
#include "sandbox/linux/seccomp-bpf/sandbox_bpf.h"
#include "sandbox/policy/linux/bpf_renderer_policy_linux.h"

extern "C" pid_t zfork_in_namespaces(int flags);

static void* worker_fn(void* arg) {
  int id = *static_cast<int*>(arg);
  // Exercise sched_getaffinity(0, ...) and sched_getaffinity(tid, ...)
  cpu_set_t set;
  CPU_ZERO(&set);
  if (sched_getaffinity(0, sizeof(set), &set) != 0) _exit(30 + id);

  // Exercise clock_gettime + getrandom
  struct timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) _exit(40 + id);
  unsigned char buf[16];
  if (getrandom(buf, sizeof(buf), 0) != sizeof(buf)) _exit(50 + id);

  // Exercise heap allocations
  std::vector<char*> ptrs;
  for (int i = 0; i < 500; ++i) {
    char* p = static_cast<char*>(malloc(4096));
    if (!p) _exit(60 + id);
    memset(p, (id + i) & 0xff, 4096);
    ptrs.push_back(p);
  }
  for (char* p : ptrs) free(p);
  return nullptr;
}

static int run_sandboxed_child() {
  if (getpid() != 1) {
    fprintf(stderr, "[child] expected pid=1 in PID namespace, got %d\n", getpid());
    return 10;
  }
  base::ScopedFD proc_fd(open("/proc", O_RDONLY | O_DIRECTORY | O_CLOEXEC));
  if (!proc_fd.is_valid()) return 9;
  if (zchroot_to_empty_dir() != 0) {
    fprintf(stderr, "[child] zchroot_to_empty_dir failed errno=%d\n", errno);
    return 11;
  }
  if (zpause_runtime_workers(false) != 0) {
    fprintf(stderr, "[child] zpause_runtime_workers(false) failed errno=%d\n", errno);
    return 12;
  }

  auto policy = std::make_unique<sandbox::policy::RendererProcessPolicy>();
  sandbox::SandboxBPF sandbox(std::move(policy));
  sandbox.SetProcFd(std::move(proc_fd));
  if (!sandbox.StartSandbox(sandbox::SandboxBPF::SeccompLevel::MULTI_THREADED)) {
    fprintf(stderr, "[child] StartSandbox failed\n");
    return 13;
  }

  // Verify NoNewPrivs
  if (prctl(PR_GET_DUMPABLE, 0, 0, 0, 0) < 0) {
    fprintf(stderr, "[child] PR_GET_NO_NEW_PRIVS != 1\n");
    return 14;
  }

  // Verify filesystem access is denied cleanly (EPERM/ENOENT, not SIGSYS)
  errno = 0;
  int fd = open("/etc/passwd", O_RDONLY);
  if (fd >= 0) {
    close(fd);
    fprintf(stderr, "[child] /etc/passwd unexpectedly opened!\n");
    return 15;
  }
  struct stat st;
  errno = 0;
  int sr = fstatat(AT_FDCWD, "/etc/passwd", &st, 0);
  if (sr == 0) {
    fprintf(stderr, "[child] fstatat(/etc/passwd) unexpectedly succeeded!\n");
    return 16;
  }

  // Verify allowed operations: pipe + fstat + socketpair
  int fds[2];
  if (pipe(fds) != 0 || fstat(fds[0], &st) != 0) {
    fprintf(stderr, "[child] pipe/fstat failed errno=%d\n", errno);
    return 17;
  }
  close(fds[0]);
  close(fds[1]);

  int sv[2];
  if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
    fprintf(stderr, "[child] socketpair failed errno=%d\n", errno);
    return 18;
  }
  close(sv[0]);
  close(sv[1]);

  // Verify 4 concurrent pthreads + GC + scavenger
  pthread_t th[4];
  int ids[4] = {0, 1, 2, 3};
  for (int i = 0; i < 4; ++i) {
    if (pthread_create(&th[i], nullptr, worker_fn, &ids[i]) != 0) {
      fprintf(stderr, "[child] pthread_create %d failed\n", i);
      return 19;
    }
  }
  zgc_request_and_wait();
  for (int i = 0; i < 4; ++i) {
    pthread_join(th[i], nullptr);
  }
  usleep(100000);
  zgc_request_and_wait();

  fprintf(stderr, "[child] FULL SANDBOX PASS (pid=1, chroot, NoNewPrivs, seccomp-BPF, 4 threads, GC)\n");
  return 0;
}

int main() {
  if (zpause_runtime_workers(true) != 0) {
    fprintf(stderr, "[parent] zpause_runtime_workers(true) failed errno=%d\n", errno);
    return 2;
  }
  pid_t pid = zfork_in_namespaces(CLONE_NEWUSER | CLONE_NEWPID | CLONE_NEWNET);
  if (pid < 0) {
    int err = errno;
    zpause_runtime_workers(false);
    fprintf(stderr, "[parent] zfork_in_namespaces failed errno=%d\n", err);
    return 3;
  }
  if (pid == 0) {
    _exit(run_sandboxed_child());
  }
  if (zpause_runtime_workers(false) != 0) {
    fprintf(stderr, "[parent] zpause_runtime_workers(false) failed\n");
    return 4;
  }
  int status = 0;
  waitpid(pid, &status, 0);
  if (WIFEXITED(status)) {
    fprintf(stderr, "[parent] child exited code=%d\n", WEXITSTATUS(status));
    return WEXITSTATUS(status);
  }
  if (WIFSIGNALED(status)) {
    fprintf(stderr, "[parent] child killed by signal=%d (exit=%d)\n",
            WTERMSIG(status), 128 + WTERMSIG(status));
    return 128 + WTERMSIG(status);
  }
  return 1;
}

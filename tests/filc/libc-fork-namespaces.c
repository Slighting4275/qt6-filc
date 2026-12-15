#define _GNU_SOURCE

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef FILC_CHECKED_LIBC
#include <stdfil.h>
#define fork_in_namespaces zfork_in_namespaces
#else
extern pid_t __libc_fork_in_namespaces(int flags);
#define fork_in_namespaces __libc_fork_in_namespaces
#endif

#ifdef FILC_NATIVE_LIBC_CONTROL
/* The host libc control uses the native ABI and has no Fil-C union metadata. */
void zhas_union(void *storage)
{
    (void)storage;
}
#endif

static const char *const namespaces[] = {
    "/proc/self/ns/user",
    "/proc/self/ns/pid",
    "/proc/self/ns/net",
};

static atomic_bool running;
static atomic_bool finish;
static volatile sig_atomic_t fork_state;

static void prepare(void) { fork_state = 1; }
static void parent(void) { fork_state = 2; }
static void child(void) { fork_state = 3; }

static void *worker(void *argument)
{
    (void)argument;
    atomic_store(&running, true);
    while (!atomic_load(&finish))
        sched_yield();
    return NULL;
}

static int check_fork(int flags, unsigned expected, const struct stat *original)
{
    int status;
    int channel[2];
    unsigned observed;
    if (pipe(channel) != 0)
        return 1;
    pid_t pid = fork_in_namespaces(flags);
    if (pid == 0) {
        close(channel[0]);
#ifdef FILC_CHECKED_LIBC
        zgc_request_and_wait();
        pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
        if (gettid() != getpid() || pthread_mutex_lock(&lock) != 0 ||
            pthread_mutex_unlock(&lock) != 0)
            _exit(7);
#endif
        observed = 0;
        for (unsigned index = 0; index < sizeof(namespaces) / sizeof(namespaces[0]); ++index) {
            struct stat current;
            if (stat(namespaces[index], &current) != 0)
                _exit(2);
            if (current.st_dev != original[index].st_dev || current.st_ino != original[index].st_ino)
                observed |= 1U << index;
        }
        const bool pid_is_init = getpid() == 1;
        const bool should_be_init = (flags & CLONE_NEWPID) != 0;
        if (fork_state != 3 || pid_is_init != should_be_init ||
            write(channel[1], &observed, sizeof(observed)) != sizeof(observed))
            _exit(3);
        _exit(0);
    }
    close(channel[1]);
    ssize_t bytes = read(channel[0], &observed, sizeof(observed));
    close(channel[0]);
    if (pid < 0 || waitpid(pid, &status, 0) != pid || fork_state != 2 ||
        !WIFEXITED(status) || WEXITSTATUS(status) != 0 ||
        bytes != sizeof(observed) || observed != expected)
        return 4;
    return 0;
}

int main(int argc, char **argv)
{
    const bool nested = argc == 2 && strcmp(argv[1], "--pid-only") == 0;
    if (argc != 1 && !nested)
        return 6;
    struct stat original[sizeof(namespaces) / sizeof(namespaces[0])];
    for (unsigned index = 0; index < sizeof(namespaces) / sizeof(namespaces[0]); ++index) {
        if (stat(namespaces[index], &original[index]) != 0)
            return 1;
    }
    if (fork_in_namespaces(CLONE_VM) != -1 || errno != EINVAL)
        return 2;
    pthread_t thread;
    if (pthread_atfork(prepare, parent, child) != 0 || pthread_create(&thread, NULL, worker, NULL) != 0)
        return 3;
    while (!atomic_load(&running))
        sched_yield();
    int reported = 0;
    const int flags[] = {0, CLONE_NEWUSER, CLONE_NEWUSER | CLONE_NEWPID | CLONE_NEWNET,
                         CLONE_NEWPID};
    const unsigned masks[] = {0, 1, 7, 2};
    const unsigned first = nested ? 3 : 0;
    const unsigned last = nested ? 4 : 3;
    for (unsigned index = first; index < last; ++index) {
        int result = check_fork(flags[index], masks[index], original);
        printf("%u %d\n", index, result);
        reported |= result;
    }
    atomic_store(&finish, true);
    if (pthread_join(thread, NULL) != 0)
        return 5;
    return reported;
}

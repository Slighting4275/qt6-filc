#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <linux/capability.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdfil.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern int capget(struct __user_cap_header_struct *, struct __user_cap_data_struct *);
extern int capset(struct __user_cap_header_struct *, const struct __user_cap_data_struct *);

static int wait_for_one_thread(void)
{
    for (unsigned retry = 0; retry < 100; ++retry) {
        struct stat tasks;
        if (stat("/proc/self/task", &tasks) != 0)
            return 1;
        if (tasks.st_nlink == 3)
            return 0;
        nanosleep(&(struct timespec){.tv_nsec = 10000000}, NULL);
    }
    return 2;
}

static int check_pause(void)
{
    if (zpause_runtime_workers(true) != 0 || wait_for_one_thread() != 0)
        return 1;
    if (zpause_runtime_workers(true) != 0 ||
        zpause_runtime_workers(false) != 0 || wait_for_one_thread() != 0)
        return 2;
    if (zpause_runtime_workers(false) != 0)
        return 3;
    if (zpause_runtime_workers(false) != -1 || errno != EINVAL)
        return 4;
    zgc_request_and_wait();
    return 0;
}

static atomic_bool worker_done;
static atomic_bool worker_started;

static void *worker(void *argument)
{
    (void)argument;
    atomic_store(&worker_started, true);
    while (!atomic_load(&worker_done))
        sched_yield();
    return NULL;
}

static int check_application_thread(void)
{
    pthread_t thread;
    if (pthread_create(&thread, NULL, worker, NULL) != 0)
        return 1;
    while (!atomic_load(&worker_started))
        sched_yield();
    const int result = zpause_runtime_workers(true);
    const int saved_errno = errno;
    atomic_store(&worker_done, true);
    if (pthread_join(thread, NULL) != 0)
        return 2;
    if (result == 0)
        zpause_runtime_workers(false);
    return result == -1 && saved_errno == EBUSY ? 0 : 3;
}

static int write_mapping(const char *path, const char *text)
{
    const int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0)
        return 1;
    const size_t length = strlen(text);
    const ssize_t written = write(fd, text, length);
    return close(fd) != 0 || written < 0 || (size_t)written != length;
}

static int write_id_maps(unsigned uid, unsigned gid)
{
    char mapping[64];
    snprintf(mapping, sizeof(mapping), "%u %u 1\n", uid, uid);
    if (write_mapping("/proc/self/uid_map", mapping) ||
        write_mapping("/proc/self/setgroups", "deny"))
        return 1;
    snprintf(mapping, sizeof(mapping), "%u %u 1\n", gid, gid);
    return write_mapping("/proc/self/gid_map", mapping);
}

static int check_credentials(unsigned uid, unsigned gid)
{
    if (zpause_runtime_workers(true) != 0 || wait_for_one_thread() != 0)
        return 10;
    if (write_id_maps(uid, gid))
        return 12;

    struct __user_cap_header_struct header = {.version = _LINUX_CAPABILITY_VERSION_3};
    const struct __user_cap_data_struct empty[_LINUX_CAPABILITY_U32S_3] = {};
    struct __user_cap_data_struct observed[_LINUX_CAPABILITY_U32S_3];
    if (capset(&header, empty) != 0 || capget(&header, observed) != 0 ||
        memcmp(empty, observed, sizeof(observed)) != 0)
        return 13;
    if (unshare(CLONE_NEWUSER) != 0 || write_id_maps(uid, gid))
        return 14;
    if (zchroot_to_empty_dir() != 0)
        return 15;
    return access("/proc/self/task", F_OK) == -1 &&
        (errno == ENOENT || errno == ESRCH) ? 0 : 16;
}

int main(void)
{
    const int busy = check_application_thread();
    printf("0 %d\n", busy);
    if (busy != 0)
        return busy;

    const int ordinary = check_pause();
    printf("1 %d\n", ordinary);
    if (ordinary != 0) {
        return ordinary;
    }
    if (zchroot_to_empty_dir() != -1 || errno != EBUSY)
        return 7;

    const unsigned uid = getuid();
    const unsigned gid = getgid();
    pid_t child = zfork_in_namespaces(CLONE_NEWUSER);
    if (child < 0)
        return 5;
    if (child == 0) {
        const int paused = check_pause();
        _exit(paused != 0 ? paused : check_credentials(uid, gid));
    }

    int status;
    if (waitpid(child, &status, 0) != child || !WIFEXITED(status) ||
        access("/proc/self/task", F_OK) != 0)
        return 6;
    printf("2 %d\n", WEXITSTATUS(status));
    return WEXITSTATUS(status);
}

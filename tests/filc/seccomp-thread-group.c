#define _GNU_SOURCE

#include <errno.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdfil.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <unistd.h>

static atomic_bool ready;
static atomic_bool installed;
static pid_t worker_result;
static int worker_no_new_privs;

static void *check_worker(void *argument)
{
    (void)argument;
    atomic_store(&ready, true);
    while (!atomic_load(&installed))
        sched_yield();
    worker_result = getpid();
    worker_no_new_privs = prctl(PR_GET_NO_NEW_PRIVS, 0UL, 0UL, 0UL, 0UL);
    return NULL;
}

int main(void)
{
    struct sock_filter filter[] = {
        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, nr)),
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, SYS_getpid, 0, 1),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ERRNO | EACCES),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
    };
    const struct sock_fprog program = {
        .len = sizeof(filter) / sizeof(filter[0]),
        .filter = filter
    };
    if (getpid() <= 0 ||
        zseccomp_filter(SECCOMP_FILTER_FLAG_TSYNC, NULL) != -1 || errno != EFAULT)
        return 1;
    if (zseccomp_filter(SECCOMP_FILTER_FLAG_NEW_LISTENER, &program) != -1 || errno != EINVAL)
        return 2;
    zlock_runtime_threads();

    pthread_t thread;
    if (pthread_create(&thread, NULL, check_worker, NULL) != 0)
        return 4;
    while (!atomic_load(&ready))
        sched_yield();

    int result = zseccomp_filter(0, &program);
    pid_t main_result = getpid();
    int main_no_new_privs = prctl(PR_GET_NO_NEW_PRIVS, 0UL, 0UL, 0UL, 0UL);
    atomic_store(&installed, true);
    if (pthread_join(thread, NULL) != 0)
        return 5;
    return result == 0 && main_result == -EACCES && worker_result == -EACCES &&
           main_no_new_privs == 1 && worker_no_new_privs == 1 ? 0 : 6;
}

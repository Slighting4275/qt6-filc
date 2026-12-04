#define _GNU_SOURCE 1
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>

static pthread_t receiver;
static volatile sig_atomic_t deliveries;
static volatile sig_atomic_t invalid;
static atomic_bool sending;
static int send_error;

static void inspect(int number, siginfo_t* info, void* machine)
{
    const ucontext_t* context = machine;
    if (number != SIGUSR1 || !info || info->si_signo != number || !context ||
        !context->uc_mcontext.gregs[REG_RIP] ||
        !context->uc_mcontext.gregs[REG_RSP] ||
        !(context->uc_mcontext.gregs[REG_EFL] & 2) ||
        context->uc_link || context->uc_mcontext.fpregs) {
        invalid = 1;
    }
    ++deliveries;
}

static void* send_signal(void* ignored)
{
    (void)ignored;
    while (!atomic_load(&sending)) {
    }
    send_error = pthread_kill(receiver, SIGUSR1);
    return NULL;
}

int main(void)
{
    struct sigaction action = { .sa_sigaction = inspect, .sa_flags = SA_SIGINFO };
    if (sigemptyset(&action.sa_mask) || sigaction(SIGUSR1, &action, NULL) ||
        raise(SIGUSR1) || deliveries != 1) {
        return 1;
    }
    receiver = pthread_self();
    pthread_t sender;
    if (pthread_create(&sender, NULL, send_signal, NULL)) {
        return 2;
    }
    atomic_store(&sending, 1);
    for (unsigned count = 0; count < 1000000000 && deliveries != 2; ++count) {
    }
    if (pthread_join(sender, NULL) || send_error || deliveries != 2 || invalid) {
        fprintf(stderr, "Captured %d signals, invalid register snapshot %d\n",
                (int)deliveries, (int)invalid);
        return 3;
    }
    puts("Immediate and asynchronous signal register snapshots passed");
}

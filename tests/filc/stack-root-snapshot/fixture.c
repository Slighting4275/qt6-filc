#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdfil.h>

extern void v8_probe_use_pointer(const unsigned char*);
extern void v8_probe_use_integer(uintptr_t);

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t condition = PTHREAD_COND_INITIALIZER;
static unsigned long worker_roots;
static int worker_ready;
static int worker_can_leave;

static unsigned long snapshot(unsigned char* arena)
{
    return zunsafe_fast_call("v8_probe_stack_roots", (uintptr_t)arena,
                             (unsigned long)V8_PROBE_HAS_ROOT_ADDRESSES, 0UL);
}

static void publish(unsigned long roots)
{
    ZASSERT(pthread_mutex_lock(&mutex) == 0);
    worker_roots = roots;
    worker_ready = 1;
    ZASSERT(pthread_cond_signal(&condition) == 0);
    while (!worker_can_leave)
        ZASSERT(pthread_cond_wait(&condition, &mutex) == 0);
    ZASSERT(pthread_mutex_unlock(&mutex) == 0);
}

__attribute__((noinline))
static unsigned long hold_roots(unsigned char* arena, int background)
{
    const unsigned char* first = arena + 17;
    const unsigned char* second = arena + 37;
    uintptr_t integer = (uintptr_t)(arena + 53);
    v8_probe_use_pointer(first);
    v8_probe_use_pointer(second);
    unsigned long roots = snapshot(arena);
    if (background)
        publish(roots);
    v8_probe_use_pointer(first);
    v8_probe_use_pointer(second);
    v8_probe_use_integer(integer);
    return roots;
}

__attribute__((noinline))
static unsigned long hold_stack_object(unsigned char* arena)
{
    /* The data-dependent index keeps this array in the stack payload. */
    const unsigned char* slots[8] = {
        arena + 17, arena + 37, arena + 37, arena + 17,
        arena + 37, arena + 17, arena + 17, arena + 37
    };
    unsigned long roots = zunsafe_fast_call("v8_probe_stack_roots", (uintptr_t)arena,
                                           (unsigned long)V8_PROBE_HAS_ROOT_ADDRESSES, 1UL);
    v8_probe_use_pointer(slots[roots & 7]);
    return roots;
}

static void* worker(void* arena)
{
    hold_roots(arena, 1);
    ZASSERT(snapshot(arena) == 0);
    return NULL;
}

int main(void)
{
    unsigned char* arena = zgc_alloc(128);
    arena[17] = 1;
    arena[37] = 2;
    /* The two managed roots share an allocation. The integer has an address
       in the same allocation but does not carry its capability. */
    unsigned long roots = hold_roots(arena, 0);
    if (roots != 3) {
        printf("current frame returned root mask %lu, expected 3\n", roots);
        return 1;
    }
    ZASSERT(snapshot(arena) == 0);

    unsigned long embedded_roots = hold_stack_object(arena);
    if (embedded_roots != 3) {
        printf("indexed stack object returned root mask %lu, expected 3\n",
               embedded_roots);
        return 2;
    }

    pthread_t thread;
    ZASSERT(pthread_create(&thread, NULL, worker, arena) == 0);
    ZASSERT(pthread_mutex_lock(&mutex) == 0);
    while (!worker_ready)
        ZASSERT(pthread_cond_wait(&condition, &mutex) == 0);
    ZASSERT(worker_roots == 3);
    ZASSERT(snapshot(arena) == 0);
    worker_can_leave = 1;
    ZASSERT(pthread_cond_signal(&condition) == 0);
    ZASSERT(pthread_mutex_unlock(&mutex) == 0);
    ZASSERT(pthread_join(thread, NULL) == 0);
    puts("Interior roots verified on current and background frames and in indexed stack slots");
}

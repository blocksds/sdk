// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to use a normal mutex with pthread_mutex_t.

#include <errno.h>
#include <stdio.h>
#include <stdio.h>
#include <pthread.h>

#include <nds.h>

static pthread_mutex_t normal;
static pthread_mutex_t errcheck;
static pthread_mutex_t recursive;

__attribute__((noreturn))
static void fatal_error(void)
{
    fprintf(stderr, "[TEST] Test failed\n");

    REG_IME = 0;
    while (1)
        swiWaitForVBlank();
}

static void check_expect(int line, int val, int expect)
{
    if (val != expect)
    {
        printf("ERROR: Line %d\nval=%d, expected=%d", line, val, expect);
        fatal_error();
    }
}

#define EXPECT(v, e)                    \
    {                                   \
        check_expect(__LINE__, v, e);   \
        errno = 0;                      \
    }

void *entrypoint_trylock(void *arg)
{
    pthread_mutex_t *lock = arg;

    if (pthread_mutex_trylock(lock) != 0)
        return (void *)errno;

    return NULL;
}

void *entrypoint_unlock(void *arg)
{
    pthread_mutex_t *lock = arg;

    if (pthread_mutex_unlock(lock) != 0)
        return (void *)errno;

    return NULL;
}

void *entrypoint_destroy(void *arg)
{
    pthread_mutex_t *lock = arg;

    if (pthread_mutex_destroy(lock) != 0)
        return (void *)errno;

    return NULL;
}

int thread_join_and_get_retval(pthread_t thread)
{
    void *retval;
    pthread_join(thread, &retval);
    return (int)retval;
}

void setup_mutexes(void)
{
    pthread_mutexattr_t attr;

    pthread_mutexattr_init(&attr);
    EXPECT(errno, 0);

    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_NORMAL);
    EXPECT(errno, 0);
    pthread_mutex_init(&normal, &attr);
    EXPECT(errno, 0);

    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_ERRORCHECK);
    EXPECT(errno, 0);
    pthread_mutex_init(&errcheck, &attr);
    EXPECT(errno, 0);

    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    EXPECT(errno, 0);
    pthread_mutex_init(&recursive, &attr);
    EXPECT(errno, 0);

    pthread_mutexattr_destroy(&attr);
    EXPECT(errno, 0);
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    // Setup all types of mutex

    setup_mutexes();

    pthread_t thread;

    // Test normal mutex

    printf("Testing normal mutex...\n");

    pthread_mutex_trylock(&normal);
    EXPECT(errno, 0);

    pthread_mutex_trylock(&normal);
    EXPECT(errno, EBUSY);

    pthread_create(&thread, NULL, entrypoint_trylock, &normal);
    EXPECT(thread_join_and_get_retval(thread), EBUSY);

    pthread_create(&thread, NULL, entrypoint_destroy, &normal);
    EXPECT(thread_join_and_get_retval(thread), EBUSY);

    pthread_mutex_destroy(&normal);
    EXPECT(errno, EBUSY);

    pthread_mutex_unlock(&normal);
    EXPECT(errno, 0);

    pthread_mutex_unlock(&normal);
    EXPECT(errno, 0);

    pthread_mutex_destroy(&normal);
    EXPECT(errno, 0);

    // Test error check mutex

    printf("Testing error check mutex...\n");

    pthread_mutex_trylock(&errcheck);
    EXPECT(errno, 0);

    pthread_mutex_trylock(&errcheck);
    EXPECT(errno, EDEADLK);

    pthread_create(&thread, NULL, entrypoint_trylock, &errcheck);
    EXPECT(thread_join_and_get_retval(thread), EBUSY);

    pthread_create(&thread, NULL, entrypoint_unlock, &errcheck);
    EXPECT(thread_join_and_get_retval(thread), EPERM);

    pthread_create(&thread, NULL, entrypoint_destroy, &errcheck);
    EXPECT(thread_join_and_get_retval(thread), EBUSY);

    pthread_mutex_destroy(&errcheck);
    EXPECT(errno, EBUSY);

    pthread_mutex_unlock(&errcheck);
    EXPECT(errno, 0);

    pthread_mutex_unlock(&errcheck);
    EXPECT(errno, EPERM);

    pthread_mutex_destroy(&errcheck);
    EXPECT(errno, 0);

    // Test recursive mutex

    printf("Testing recursive mutex...\n");

    pthread_mutex_trylock(&recursive);
    EXPECT(errno, 0);

    pthread_mutex_trylock(&recursive);
    EXPECT(errno, 0);

    pthread_create(&thread, NULL, entrypoint_trylock, &recursive);
    EXPECT(thread_join_and_get_retval(thread), EBUSY);

    pthread_create(&thread, NULL, entrypoint_unlock, &recursive);
    EXPECT(thread_join_and_get_retval(thread), EPERM);

    pthread_create(&thread, NULL, entrypoint_destroy, &recursive);
    EXPECT(thread_join_and_get_retval(thread), EBUSY);

    pthread_mutex_destroy(&recursive);
    EXPECT(errno, EBUSY);

    pthread_mutex_unlock(&recursive);
    EXPECT(errno, 0);

    pthread_mutex_destroy(&recursive);
    EXPECT(errno, EBUSY);

    pthread_mutex_unlock(&recursive);
    EXPECT(errno, 0);

    pthread_mutex_unlock(&recursive);
    EXPECT(errno, EPERM);

    pthread_mutex_destroy(&recursive);
    EXPECT(errno, 0);

    // Done!

    fprintf(stderr, "[TEST] Test passed\n");
    printf("\nPress START to exit to loader\n");

    while (1)
    {
        usleep(20000);
        // You can also use cothread_yield_irq(IRQ_VBLANK) or swiWaitForVBlank()
        // instead of usleep().

        scanKeys();

        if (keysDown() & KEY_START)
            break;
    }
}

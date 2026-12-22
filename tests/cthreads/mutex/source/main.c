// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This test verifies the behaviour of all C standard mutex types.

#include <stdio.h>
#include <stdio.h>
#include <threads.h>

#include <nds.h>

static mtx_t normal;
static mtx_t timed;
static mtx_t recursive;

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

#define EXPECT(v, e) check_expect(__LINE__, v, e)

int entrypoint_trylock(void *arg)
{
    mtx_t *lock = arg;
    return mtx_trylock(lock);
}

int entrypoint_unlock(void *arg)
{
    mtx_t *lock = arg;
    return mtx_unlock(lock);
}

int thread_join_and_get_retval(thrd_t thread)
{
    int retval;
    thrd_join(thread, &retval);
    return retval;
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    // Setup all types of mutex

    int ret;

    ret = mtx_init(&normal, mtx_plain);
    EXPECT(ret, 0);

    ret = mtx_init(&timed, mtx_plain | mtx_timed);
    EXPECT(ret, 0);

    ret = mtx_init(&recursive, mtx_plain | mtx_recursive);
    EXPECT(ret, 0);

    thrd_t thread;

    struct timespec delay =
    {
        .tv_sec = 0,
        .tv_nsec = 20000,
    };

    // Test normal mutex

    printf("Testing normal mutex...\n");

    ret = mtx_trylock(&normal);
    EXPECT(ret, thrd_success);

    ret = mtx_trylock(&normal);
    EXPECT(ret, thrd_busy);

    ret = mtx_timedlock(&normal, &delay);
    EXPECT(ret, thrd_error);

    thrd_create(&thread, entrypoint_trylock, &normal);
    EXPECT(thread_join_and_get_retval(thread), thrd_busy);

    ret = mtx_unlock(&normal);
    EXPECT(ret, 0);

    ret = mtx_unlock(&normal);
    EXPECT(ret, thrd_error);

    mtx_destroy(&normal);

    // Test timed mutex

    printf("Testing timed mutex...\n");

    ret = mtx_timedlock(&timed, &delay);
    EXPECT(ret, thrd_success);

    ret = mtx_trylock(&timed);
    EXPECT(ret, thrd_busy);

    ret = mtx_timedlock(&timed, &delay);
    EXPECT(ret, thrd_timedout);

    thrd_create(&thread, entrypoint_trylock, &timed);
    EXPECT(thread_join_and_get_retval(thread), thrd_busy);

    ret = mtx_unlock(&timed);
    EXPECT(ret, 0);

    ret = mtx_unlock(&timed);
    EXPECT(ret, thrd_error);

    mtx_destroy(&timed);

    // Test recursive mutex

    printf("Testing recursive mutex...\n");

    ret = mtx_trylock(&recursive);
    EXPECT(ret, 0);

    ret = mtx_trylock(&recursive);
    EXPECT(ret, 0);

    ret = mtx_timedlock(&recursive, &delay);
    EXPECT(ret, thrd_error);

    thrd_create(&thread, entrypoint_trylock, &recursive);
    EXPECT(thread_join_and_get_retval(thread), thrd_busy);

    thrd_create(&thread, entrypoint_unlock, &recursive);
    EXPECT(thread_join_and_get_retval(thread), thrd_error);

    ret = mtx_unlock(&recursive);
    EXPECT(ret, 0);

    ret = mtx_unlock(&recursive);
    EXPECT(ret, 0);

    ret = mtx_unlock(&normal);
    EXPECT(ret, thrd_error);

    mtx_destroy(&recursive);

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

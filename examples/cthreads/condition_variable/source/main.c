// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to use condition variables.

#include <stdio.h>
#include <threads.h>

#include <nds.h>

#define MAX_COUNT 10

// This is a variable shared by both threads
static int count = 0;

static mtx_t count_lock;
static cnd_t count_cond;

int thread_entrypoint_1(void *arg)
{
    printf("T1: Start\n");

    printf("T1: Waiting for cond var\n");

    // We wait here until the counter has reached the desired value
    mtx_lock(&count_lock);
    while (count < MAX_COUNT)
    {
        cnd_wait(&count_cond, &count_lock);
    }
    mtx_unlock(&count_lock);

    printf("T1: End\n");

    return 0;
}

int thread_entrypoint_2(void *arg)
{
    printf("T2: Start\n");

    // Increment variable slowly while holding its mutex
    mtx_lock(&count_lock);
    while (count < MAX_COUNT)
    {
        usleep(100000);
        count++;
    }
    mtx_unlock(&count_lock);

    printf("T2: Ready to signal\n");

    // Signal the other thread so that it can continue
    cnd_signal(&count_cond);

    printf("T2: End\n");

    return 0;
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    thrd_t t1, t2;

    mtx_init(&count_lock, mtx_plain);
    cnd_init(&count_cond);

    thrd_create(&t1, thread_entrypoint_1, NULL);
    thrd_create(&t2, thread_entrypoint_2, NULL);

    thrd_join(t1, NULL);
    thrd_join(t2, NULL);

    mtx_destroy(&count_lock);
    cnd_destroy(&count_cond);

    fprintf(stderr, "[TEST] Test passed\n");
    printf("Press START to exit to loader\n");

    while (1)
    {
        usleep(20000);
        // You can also use cothread_yield_irq(IRQ_VBLANK) or swiWaitForVBlank()
        // instead of usleep().

        scanKeys();

        if (keysDown() & KEY_START)
            break;
    }

    return 0;
}

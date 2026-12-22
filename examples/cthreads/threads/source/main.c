// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to create joinable and detached threads.

#include <errno.h>
#include <stdio.h>
#include <stdio.h>
#include <threads.h>

#include <nds.h>

#define NUM_THREADS_JOINABLE 5
#define NUM_THREADS_DETACHED 5

mtx_t console_mutex;

int thread_entrypoint(void *arg)
{
    int index = (int)arg;

    mtx_lock(&console_mutex);
    printf("%d: Thread start\n", index);
    mtx_unlock(&console_mutex);

    usleep(100000);

    mtx_lock(&console_mutex);
    printf("%d: Thread end\n", index);
    mtx_unlock(&console_mutex);

    thrd_exit(0);
    // You can also return 0 to achieve the same effect.
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    thrd_t thr_joinable[NUM_THREADS_JOINABLE];
    thrd_t thr_detached[NUM_THREADS_DETACHED];

    mtx_init(&console_mutex, mtx_plain);

    for (int i = 0; i < NUM_THREADS_JOINABLE; i++)
        thrd_create(&thr_joinable[i], thread_entrypoint, (void *)i);

    for (int i = 0; i < NUM_THREADS_DETACHED; i++)
    {
        thrd_create(&thr_detached[i], thread_entrypoint, (void *)(i + 100));
        thrd_detach(thr_detached[i]);
    }

    sleep(1);

    for (int i = 0; i < NUM_THREADS_JOINABLE; i++)
        thrd_join(thr_joinable[i], NULL);

    bool detached_thread_has_joined = false;
    for (int i = 0; i < NUM_THREADS_DETACHED; i++)
    {
        // Detached threads can't be joined
        if (thrd_join(thr_detached[i], NULL) != thrd_error)
        {
            printf("Error: Detached thread joined %d", i);
            detached_thread_has_joined = true;
        }
    }

    mtx_destroy(&console_mutex);

    if (detached_thread_has_joined)
        fprintf(stderr, "[TEST] Test failed\n");
    else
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

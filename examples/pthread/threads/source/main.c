// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to create joinable and detached threads.

#include <errno.h>
#include <stdio.h>
#include <stdio.h>
#include <pthread.h>

#include <nds.h>

#define NUM_THREADS_JOINABLE 5
#define NUM_THREADS_DETACHED 5

pthread_mutex_t console_mutex = PTHREAD_MUTEX_INITIALIZER;

void *thread_entrypoint(void *arg)
{
    int index = (int)arg;

    pthread_mutex_lock(&console_mutex);
    printf("%d: Thread start\n", index);
    pthread_mutex_unlock(&console_mutex);

    usleep(100000);

    pthread_mutex_lock(&console_mutex);
    printf("%d: Thread end\n", index);
    pthread_mutex_unlock(&console_mutex);

    pthread_exit(NULL);
    // You can also return NULL to achieve the same effect.
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    pthread_t thr_joinable[NUM_THREADS_JOINABLE];
    pthread_t thr_detached[NUM_THREADS_DETACHED];

    for (int i = 0; i < NUM_THREADS_JOINABLE; i++)
        pthread_create(&thr_joinable[i], NULL, thread_entrypoint, (void *)i);

    for (int i = 0; i < NUM_THREADS_DETACHED; i++)
    {
        // You can achieve a similar effect by calling pthread_detach() after
        // creating the thr_joinable, but this way the example shows how to use
        // pthread_attr_t.

        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

        pthread_create(&thr_detached[i], &attr, thread_entrypoint, (void *)(i + 100));

        pthread_attr_destroy(&attr);
    }

    sleep(1);

    for (int i = 0; i < NUM_THREADS_JOINABLE; i++)
        pthread_join(thr_joinable[i], NULL);

    bool detached_thread_has_joined = false;
    for (int i = 0; i < NUM_THREADS_DETACHED; i++)
    {
        // Detached threads can't be joined
        if (pthread_join(thr_detached[i], NULL) != -1)
        {
            printf("Error: Detached thread joined %d", i);
            detached_thread_has_joined = true;
        }
    }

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

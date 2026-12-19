// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to use pthread_barrier_t.

#include <errno.h>
#include <stdio.h>
#include <stdio.h>
#include <pthread.h>

#include <nds.h>

#define NUM_THREADS 10

static pthread_barrier_t barrier;

void *thread_entrypoint(void *arg)
{
    int index = (int)arg;

    int count = 0;

    usleep(100000);

    int ret = pthread_barrier_wait(&barrier);
    if (ret == PTHREAD_BARRIER_SERIAL_THREAD)
    {
        printf("1st: Thread %d selected!\n", index);
        count++;
    }

    // The barrier resets after it is unlocked

    ret = pthread_barrier_wait(&barrier);
    if (ret == PTHREAD_BARRIER_SERIAL_THREAD)
    {
        printf("2nd: Thread %d selected!\n", index);
        count++;
    }

    return (void *)count;
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    pthread_t thread[NUM_THREADS];

    pthread_barrier_init(&barrier, NULL, NUM_THREADS);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&thread[i], NULL, thread_entrypoint, (void *)i);

    int count_selected = 0;
    for (int i = 0; i < NUM_THREADS; i++)
    {
        void *retval;
        pthread_join(thread[i], &retval);

        count_selected += (int)retval;
    }

    pthread_barrier_destroy(&barrier);

    if (count_selected != 2)
    {
        fprintf(stderr, "[TEST] Test failed\n");
        printf("%d serial threads != 2\n", count_selected);
    }
    else
    {
        fprintf(stderr, "[TEST] Test passed\n");
    }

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

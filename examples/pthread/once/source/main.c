// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to use pthread_once_t.

#include <errno.h>
#include <stdio.h>
#include <stdio.h>
#include <pthread.h>

#include <nds.h>

#define NUM_THREADS 20

static pthread_once_t once = PTHREAD_ONCE_INIT;

static int once_count = 0;

void once_routine(void)
{
    // This should only run once, but let's add a critical section in case there
    // is a bug in pthread_once() and the function is called more than once.
    int oldIME = enterCriticalSection();
    once_count++;
    leaveCriticalSection(oldIME);
}

void *thread_entrypoint(void *arg)
{
    pthread_once(&once, once_routine);
    return NULL;
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    pthread_t thread[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&thread[i], NULL, thread_entrypoint, (void *)i);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(thread[i], NULL);

    if (once_count == 1)
    {
        fprintf(stderr, "[TEST] Test passed\n");
        printf("Function has run once\n");
    }
    else
    {
        printf("Function has run %d times != 1\n", once_count);
        fprintf(stderr, "[TEST] Test failed\n");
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

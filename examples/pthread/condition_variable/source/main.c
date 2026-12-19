// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to use pthread_cond_t.

#include <stdio.h>
#include <pthread.h>

#include <nds.h>

#define MAX_COUNT 10

// This is a variable shared by both threads
static int count = 0;

static pthread_mutex_t count_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t count_cond = PTHREAD_COND_INITIALIZER;

void *thread_entrypoint_1(void *arg)
{
    printf("T1: Start\n");

    printf("T1: Waiting for cond var\n");

    // We wait here until the counter has reached the desired value
    pthread_mutex_lock(&count_lock);
    while (count < MAX_COUNT)
    {
        pthread_cond_wait(&count_cond, &count_lock);
    }
    pthread_mutex_unlock(&count_lock);

    printf("T1: End\n");

    return NULL;
}

void *thread_entrypoint_2(void *arg)
{
    printf("T2: Start\n");

    // Increment variable slowly while holding its mutex
    pthread_mutex_lock(&count_lock);
    while (count < MAX_COUNT)
    {
        usleep(100000);
        count++;
    }
    pthread_mutex_unlock(&count_lock);

    printf("T2: Ready to signal\n");

    // Signal the other thread so that it can continue
    pthread_cond_signal(&count_cond);

    printf("T2: End\n");

    return NULL;
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    pthread_t t1, t2;

    pthread_create(&t1, NULL, thread_entrypoint_1, NULL);
    pthread_create(&t2, NULL, thread_entrypoint_2, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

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

// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to use pthread_barrier_t.

#include <errno.h>
#include <stdio.h>
#include <stdio.h>
#include <pthread.h>

#include <nds.h>

static pthread_spinlock_t lock;

int count;
int total_produced, total_consumed;

void *entrypoint_producer(void *arg)
{
    printf("Producing...\n");

    while (1)
    {
        pthread_spin_lock(&lock);
        count++;
        total_produced++;
        pthread_spin_unlock(&lock);

        usleep(100);

        if (total_produced == 20000)
            break;
    }

    return NULL;
}

void *entrypoint_consumer(void *arg)
{
    printf("Consuming...\n");

    while (1)
    {
        if (pthread_spin_trylock(&lock) == 0)
        {
            if (count > 0)
            {
                count--;
                total_consumed++;
            }
            pthread_spin_unlock(&lock);
        }

        usleep(100);

        if (total_consumed == 20000)
            break;
    }

    return NULL;
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    pthread_t th1, th2;

    pthread_spin_init(&lock, PTHREAD_PROCESS_PRIVATE);

    pthread_create(&th1, NULL, entrypoint_producer, NULL);
    pthread_create(&th2, NULL, entrypoint_consumer, NULL);

    pthread_join(th1, NULL);
    pthread_join(th2, NULL);

    pthread_spin_destroy(&lock);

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

// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2023-2026

#include <stdio.h>

#include <nds.h>
#include <nds/cothread.h>

cosema_t semaphore_producer_ready, semaphore_consumer_ready;

int count;
int total_produced, total_consumed, total_timeouts;

int entrypoint_producer(void *arg)
{
    while (1)
    {
        cosema_wait(&semaphore_consumer_ready);

        count++;
        total_produced++;
        usleep(10000 + rand() % 10000);

        cosema_signal(&semaphore_producer_ready);

        usleep(5000 + rand() % 5000);
    }

    return 0;
}

int entrypoint_consumer(void *arg)
{
    while (1)
    {
        if (cosema_wait_timeout(&semaphore_producer_ready, 7000))
        {
            if (count > 0)
            {
                count--;
                total_consumed++;
                usleep(1000 + rand() % 1000);
            }
            cosema_signal(&semaphore_consumer_ready);
        }
        else
        {
            // Keep track of how many times we timed out
            total_timeouts++;
        }
        usleep(1000 + rand() % 1000);
    }

    return 0;
}

int main(int argc, char **argv)
{
    consoleDemoInit();

    consoleDebugInit(DebugDevice_NOCASH);

    cosema_init(&semaphore_producer_ready, 0);
    cosema_init(&semaphore_consumer_ready, 0);

    if (cothread_create(entrypoint_consumer, NULL, 0, COTHREAD_DETACHED) == -1)
    {
        printf("Failed to create consumer\n");
        while (1)
            swiWaitForVBlank();
    }

    if (cothread_create(entrypoint_producer, NULL, 0, COTHREAD_DETACHED) == -1)
    {
        printf("Failed to create producer\n");
        while (1)
            swiWaitForVBlank();
    }

    // Give the main thread high priority so that the screen refresh is fluid
    cothread_set_priority(0, 10);

    // 2000 IRQs per second (~33 per frame)
    cothread_setup_time_slicing_system_counter(2000);

    // Wait until both threads have had a chance to start and they are waiting
    // for the other one to send a signal.
    cothread_yield_irq(IRQ_VBLANK);

    // Send an initial signal to wake up the producer
    cosema_signal(&semaphore_consumer_ready);

    consoleSetCursor(NULL, 0, 18);
    printf("Press START to exit to loader\n");

    bool test_end = false;

    while (1)
    {
        cothread_yield_irq(IRQ_VBLANK);

        consoleSetCursor(NULL, 0, 0);
        printf("Count:          %10d\n", count);
        printf("Total produced: %10d\n", total_produced);
        printf("Total consumed: %10d\n", total_consumed);
        printf("Total timeouts: %10d\n", total_timeouts);

        scanKeys();

        if (keysDown() & KEY_START)
            break;

        if (test_end == false)
        {
            if (total_produced > 300)
            {
                test_end = true;

                if ((total_consumed >= (total_produced - 1))
                    && (total_consumed <= total_produced)
                    && (total_timeouts > 100))
                {
                    fprintf(stderr, "[TEST] Test passed\n");
                }
                else
                {
                    fprintf(stderr, "[TEST] Test failed\n");
                }
            }
        }
    }

    return 0;
}

// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2023-2026

// This example sets up two message queues to send messages between two threads.

#include <stdio.h>

#include <nds.h>
#include <nds/cothread.h>

static comq_t queue_1, queue_2;

static int order_1, order_2;

int entrypoint_1(void *arg)
{
    (void)arg;

    while (1)
    {
        comq_post(&queue_1, order_1);

        uintptr_t recv;
        comq_fetch(&queue_2, &recv);

        if (recv != order_1)
        {
            printf("Thread 1: %zu != %zu\n", recv, order_1);
            fprintf(stderr, "[TEST] Test failed\n");
            REG_IME = 0;
            while (1)
                swiWaitForVBlank();
        }

        order_1++;
    }

    return 0;
}

int entrypoint_2(void *arg)
{
    (void)arg;

    while (1)
    {
        comq_post(&queue_2, order_2);

        uintptr_t recv;
        comq_fetch(&queue_1, &recv);

        if (recv != order_2)
        {
            printf("Thread 2: %zu != %zu\n", recv, order_2);
            fprintf(stderr, "[TEST] Test failed\n");
            REG_IME = 0;
            while (1)
                swiWaitForVBlank();
        }

        order_2++;

        if (order_2 == 100)
            break;
    }

    return 0;
}

int main(int argc, char **argv)
{
    consoleDemoInit();

    consoleDebugInit(DebugDevice_NOCASH);

    comq_init(&queue_1, 5);
    comq_init(&queue_2, 1);

    if (cothread_create(entrypoint_1, NULL, 0, COTHREAD_DETACHED) == -1)
    {
        printf("Failed to create thread 1\n");
        while (1)
            swiWaitForVBlank();
    }

    if (cothread_create(entrypoint_2, NULL, 0, COTHREAD_DETACHED) == -1)
    {
        printf("Failed to create thread 2\n");
        while (1)
            swiWaitForVBlank();
    }

    // Give the main thread high priority so that the screen refresh is fluid
    cothread_set_priority(0, 10);

    // 2000 IRQs per second (~33 per frame)
    cothread_setup_time_slicing_system_counter(2000);

    consoleSetCursor(NULL, 0, 18);
    printf("Press START to exit to loader\n");

    bool test_passed = false;

    while (1)
    {
        cothread_yield_irq(IRQ_VBLANK);

        consoleSetCursor(NULL, 0, 0);
        printf("Thread 1: %10d\n", order_1);
        printf("Thread 2: %10d\n", order_2);

        scanKeys();

        if (keysDown() & KEY_START)
            break;

        if (test_passed == false)
        {
            if (order_1 > 200000)
            {
                int diff = order_1 - order_2;

                if ((diff >= -2) && (diff <= 2))
                {
                    test_passed = true;
                    fprintf(stderr, "[TEST] Test passed\n");
                }
            }
        }
    }

    return 0;
}

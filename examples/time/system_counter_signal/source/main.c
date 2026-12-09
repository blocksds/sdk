// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to schedule a time-based task that sends a signal
// after the specified time has passed. This can be used to wake up threads
// automatically.

#include <stdio.h>

#include <nds.h>

#define SIGNAL_ID 0x12345

static volatile int counter = 0;

int my_thread(void *arg)
{
    (void)arg;

    for (int i = 0; i < 60; i++)
    {
        counter++;
        cothread_yield_irq(IRQ_VBLANK);
    }

    // Sleep for one second
    system_counter_task_t task;
    systemCounterTaskNewSendSignal(&task, SIGNAL_ID, systemCounterMsecsToTicks(1000));

    cothread_yield_signal(SIGNAL_ID);

    for (int i = 0; i < 60; i++)
    {
        counter++;
        cothread_yield_irq(IRQ_VBLANK);
    }

    return 0;
}

int main(int argc, char **argv)
{
    consoleDemoInit();

    consoleDebugInit(DebugDevice_NOCASH);

    cothread_create(my_thread, NULL, 0, COTHREAD_DETACHED);

    int test_frames = 0;

    while (1)
    {
        swiWaitForVBlank();

        consoleClear();

        // Print timer status
        printf("Counter: %3d\n", counter);
        printf("\n");
        printf("Press START to exit");

        scanKeys();

        if (keysDown() & KEY_START)
            break;

        // Automated testing code
        {
            test_frames++;
            if (test_frames == 90)
            {
                bool passed = true;

                if (counter != 60)
                    passed = false;

                if (!passed)
                    fprintf(stderr, "[TEST] Test failed\n");
            }
            else if (test_frames == 200)
            {
                bool passed = true;

                if (counter != 120)
                    passed = false;

                if (passed)
                    fprintf(stderr, "[TEST] Test passed\n");
                else
                    fprintf(stderr, "[TEST] Test failed\n");
            }
        }
    }

    return 0;
}

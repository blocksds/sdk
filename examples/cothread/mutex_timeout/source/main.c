// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2023-2026

// This example shows how to try to acquire a mutex with timeout.

#include <stdio.h>

#include <nds.h>
#include <nds/cothread.h>

comutex_t mutex;
int count;
int total_produced, total_consumed, total_timeouts;

int entrypoint_producer(void *arg)
{
    while (1)
    {
        comutex_acquire(&mutex);
        count++;
        total_produced++;
        usleep(10000 + rand() % 10000);
        comutex_release(&mutex);

        usleep(5000 + rand() % 5000);
    }

    return 0;
}

int entrypoint_consumer(void *arg)
{
    while (1)
    {
        if (comutex_acquire_timeout(&mutex, 7000))
        {
            if (count > 0)
            {
                count--;
                total_consumed++;
                usleep(1000 + rand() % 1000);
            }
            comutex_release(&mutex);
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
    PrintConsole topScreen;
    videoSetMode(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    consoleInit(&topScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);

    consoleDemoInit();

    consoleDebugInit(DebugDevice_NOCASH);

    comutex_init(&mutex);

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

    // The preemptive scheduler changes thread contexts whenever there is an
    // interrupt. However, if we only do that once per frame, with the VBL
    // interrupt, threads won't switch context very frequently. Instead,
    // setup a timer task to cause IRQs so that the scheduler switches between
    // our threads frequently.
    // 2000 IRQs per second (~33 per frame)
    cothread_setup_time_slicing_system_counter(2000);

    consoleSetCursor(NULL, 0, 18);
    printf("Press START to exit to loader\n");

    bool test_passed = false;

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

        if (test_passed == false)
        {
            if (total_produced > 200)
            {
                // Allow for a big margin of error
                if ((total_consumed > 180) && (total_timeouts > 100))
                {
                    test_passed = true;
                    fprintf(stderr, "[TEST] Test passed\n");
                }
            }
        }
    }

    return 0;
}

// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to schedule time-based tasks using the system counter
// of libnds. All tasks are scheduled using only one hardware timers 2 and 3.
// The callbacks run from an interrupt handler.

#include <stdio.h>

#include <nds.h>

static int task_count[4];

uint32_t timer0_handler(void *arg)
{
    task_count[0]++;
    return systemCounterMsecsToTicks(20);
}

uint32_t timer1_handler(void *arg)
{
    task_count[1]++;
    return systemCounterMsecsToTicks(40);
}

uint32_t timer2_handler(void *arg)
{
    task_count[2]++;
    return 0;
}

uint32_t timer3_handler(void *arg)
{
    task_count[3]++;
    return systemCounterMsecsToTicks(task_count[3]);
}

int main(int argc, char **argv)
{
    consoleDemoInit();

    consoleDebugInit(DebugDevice_NOCASH);

    // A system_counter_task_t holds information about a task. You can't free
    // them until the task is finished.
    system_counter_task_t task[4];

    // Timer 0 fires twice as fast as timer 1
    systemCounterTaskNew(&task[0], timer0_handler, NULL, systemCounterMsecsToTicks(500));
    systemCounterTaskNew(&task[1], timer1_handler, NULL, systemCounterMsecsToTicks(500));

    // Timer 2 fires once
    systemCounterTaskNew(&task[2], timer2_handler, NULL, systemCounterMsecsToTicks(2000));

    // Timer 3 fires slower as time passes
    systemCounterTaskNew(&task[3], timer3_handler, NULL, systemCounterMsecsToTicks(100));

    int frames_left_for_test = 300; // 5 seconds

    while (1)
    {
        swiWaitForVBlank();

        consoleClear();

        // Print task status
        printf("T0 %6d\n", task_count[0]);
        printf("T1 %6d\n", task_count[1]);
        printf("T2 %6d\n", task_count[2]);
        printf("T3 %6d\n", task_count[3]);
        printf("\n");
        printf("Press START to exit");

        scanKeys();

        if (keysDown() & KEY_START)
            break;

        // Automated testing code
        if (frames_left_for_test > 0)
        {
            frames_left_for_test--;
            if (frames_left_for_test == 0)
            {
                bool passed = true;

                if ((task_count[0] < 223) || (task_count[0] > 227))
                    passed = false;

                int delta = task_count[0] - (2 * task_count[1]);
                if ((delta < -2) || (delta > 2))
                    passed = false;

                if (task_count[2] != 1)
                    passed = false;

                if ((task_count[3] < 97) || (task_count[3] > 102))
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

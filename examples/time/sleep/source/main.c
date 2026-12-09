// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2023-2026

// This example compares two timers and two threads that increase counters at
// the same pace to see that they are equivalent.

#include <stdio.h>
#include <time.h>

#include <nds.h>

static volatile int timer0_count = 0;
static volatile int timer1_count = 0;

static volatile int thread0_count = 0;
static volatile int thread1_count = 0;

void timer0_handler(void)
{
    timer0_count++;
}

void timer1_handler(void)
{
    timer1_count++;
}

int thread0_entrypoint(void *arg)
{
    (void)arg;

    while (1)
    {
        sleep(1);
        thread0_count++;
    }
}

int thread1_entrypoint(void *arg)
{
    (void)arg;

    while (1)
    {
        usleep(100000);
        thread1_count++;
    }
}

int main(int argc, char **argv)
{
    consoleDemoInit();

    consoleDebugInit(DebugDevice_NOCASH);

    cothread_create(thread0_entrypoint, NULL, 0, COTHREAD_DETACHED);
    cothread_create(thread1_entrypoint, NULL, 0, COTHREAD_DETACHED);

    // Timer 0 will be called every second
    timerStart(0, ClockDivider_1024, timerFreqToTicks_1024(1), timer0_handler);

    // Timer 1 will be called 10 times per second
    timerStart(1, ClockDivider_256, timerFreqToTicks_256(10), timer1_handler);

    int frames_left_for_test = 310; // 5 seconds and a bit

    while (1)
    {
        swiWaitForVBlank();

        consoleClear();

        // Print current time
        char str[100];
        time_t t = time(NULL);
        struct tm *tmp = localtime(&t);
        printf("Current time:\n\n");
        if (strftime(str, sizeof(str), "%Y-%m-%dT%H:%M:%S%z", tmp) == 0)
            snprintf(str, sizeof(str), "Failed to get time");
        printf("%s\n\n", str);

        // Print timer status
        printf("Timer  0: %4d\n", timer0_count);
        printf("Thread 0: %4d\n", thread0_count);
        printf("Timer  1: %4d\n", timer1_count);
        printf("Thread 1: %4d\n", thread1_count);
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

                if ((timer0_count != 5) || (thread0_count != 5))
                    passed = false;

                if ((timer1_count < 49) && (timer1_count > 52))
                    passed = false;

                if ((thread1_count < 49) && (thread1_count > 52))
                    passed = false;

                if (passed)
                    fprintf(stderr, "[TEST] Test passed\n");
                else
                    fprintf(stderr, "[TEST] Test failed\n");

                REG_IME = 0;
                while(1);
            }
        }
    }

    return 0;
}

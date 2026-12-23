// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

#include <stdio.h>

#include <nds.h>
#include <nds/cothread.h>

static cosema_t semaphore;
static bool test_failed;

int entrypoint_try_wait(void *arg)
{
    uint32_t expected = (uint32_t)arg;

    if (cosema_wait_timeout(&semaphore, 70 * 1000))
    {
        if (expected == 0)
        {
            consolePrintString("error: semaphore acquired\n");
            test_failed = true;
        }

        cosema_signal(&semaphore);
    }
    else
    {
        if (expected == 1)
        {
            consolePrintString("error: semaphore not acquired\n");
            test_failed = true;
        }
    }

    return 0;
}

int entrypoint_primary(void *arg)
{
    // Create a thread that wants to acquire the semaphore we've just acquired.
    // We're going to wait for too long so it is expected that the thread never
    // acquires the semaphore.

    test_failed = false;

    cosema_wait(&semaphore);
    cothread_create(entrypoint_try_wait, (void *)0, 0, COTHREAD_DETACHED);
    usleep(100 * 1000);
    cosema_signal(&semaphore);

    if (test_failed)
    {
        fprintf(stderr, "[TEST] Test failed\n");
        return 0;
    }

    // Create a thread that wants to acquire the semaphore we've just acquired.
    // We're going to wait for less time so the thread should acquire the
    // semaphore.

    test_failed = false;

    cosema_wait(&semaphore);
    cothread_create(entrypoint_try_wait, (void *)1, 0, COTHREAD_DETACHED);
    usleep(50 * 1000);
    cosema_signal(&semaphore);

    if (test_failed)
    {
        fprintf(stderr, "[TEST] Test failed\n");
        return 0;
    }

    // All tests passed!

    printf("Test passed\n");
    fprintf(stderr, "[TEST] Test passed\n");

    return 0;
}

int main(int argc, char **argv)
{
    consoleDemoInit();

    consoleDebugInit(DebugDevice_NOCASH);

    // Initialize the semaphore signalled
    cosema_init(&semaphore, 1);

    cothread_create(entrypoint_primary, NULL, 0, COTHREAD_DETACHED);

    printf("Press START to exit to loader\n\n\n\n");

    while (1)
    {
        cothread_yield_irq(IRQ_VBLANK);

        scanKeys();

        if (keysDown() & KEY_START)
            break;
    }

    return 0;
}

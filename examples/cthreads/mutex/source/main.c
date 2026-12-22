// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to use a normal mutex with C threads functions.

#include <errno.h>
#include <stdio.h>
#include <stdio.h>
#include <threads.h>

#include <nds.h>

static mtx_t lock;

int count;
int total_produced, total_consumed;

int entrypoint_producer(void *arg)
{
    printf("Producing...\n");

    while (1)
    {
        mtx_lock(&lock);
        count++;
        total_produced++;
        mtx_unlock(&lock);

        usleep(100);

        if (total_produced == 20000)
            break;
    }

    return 0;
}

int entrypoint_consumer(void *arg)
{
    printf("Consuming...\n");

    while (1)
    {
        if (mtx_trylock(&lock) == 0)
        {
            if (count > 0)
            {
                count--;
                total_consumed++;
            }
            mtx_unlock(&lock);
        }

        usleep(100);

        if (total_consumed == 20000)
            break;
    }

    return 0;
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    thrd_t th1, th2;

    mtx_init(&lock, mtx_plain);

    thrd_create(&th1, entrypoint_producer, NULL);
    thrd_create(&th2, entrypoint_consumer, NULL);

    thrd_join(th1, NULL);
    thrd_join(th2, NULL);

    mtx_destroy(&lock);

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

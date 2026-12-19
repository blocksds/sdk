// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to use pthread_key_t.

#include <errno.h>
#include <stdio.h>
#include <stdio.h>
#include <pthread.h>

#include <nds.h>

#define NUM_THREADS 5

// Key for the thread-specific buffer
static pthread_key_t buffer_key;

// Free the thread-specific buffer
static void buffer_destroy(void *buf)
{
    printf("Freeing: %p\n", buf);
    free(buf);

    // TODO: We should check that we have freed all the buffers that we have
    // allocated manually.
}

void *thread_entrypoint(void *arg)
{
    const char *reference = arg;

    char *new_buf = strdup(reference);
    assert(new_buf);

    printf("Allocated: %p\n", new_buf);

    pthread_setspecific(buffer_key, new_buf);

    usleep(100000);

    const char *result = (const char *)pthread_getspecific(buffer_key);
    if (strcmp(result, reference) != 0)
        return (void *)-1;

    return NULL;
}

int main(int argc, char **argv)
{
    consoleDemoInit();
    consoleDebugInit(DebugDevice_NOCASH);

    cothread_setup_time_slicing_system_counter(2000);

    pthread_key_create(&buffer_key, buffer_destroy);

    pthread_t thread[NUM_THREADS];
    const char *strings[NUM_THREADS] = {
        "name 1", "name 2", "name 3", "name 4", "name 5"
    };

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&thread[i], NULL, thread_entrypoint, (void *)strings[i]);

    sleep(1);

    for (int i = 0; i < NUM_THREADS; i++)
    {
        void *retval;
        pthread_join(thread[i], &retval);

        if (retval != NULL)
        {
            fprintf(stderr, "[TEST] Test failed\n");
            printf("Thread %d failed\n", i);
            while (1)
                swiWaitForVBlank();
        }
    }

    pthread_key_delete(buffer_key);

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
}

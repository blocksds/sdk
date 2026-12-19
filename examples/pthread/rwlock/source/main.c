// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2026

// This example shows how to create rwlock objects. They can be hold by one
// single thread while in write mode, or by multiple threads when in read mode.
// This is useful for, for example, a system in which one thread is writing game
// status to a shared struct but many threads read from the same struct.

#include <errno.h>
#include <stdio.h>
#include <stdio.h>
#include <pthread.h>

#include <nds.h>

__attribute__((noreturn))
static void fatal_error(void)
{
    fprintf(stderr, "[TEST] Test failed\n");

    REG_IME = 0;
    while (1)
        swiWaitForVBlank();
}

static void check_success(char *string, int line, int rc)
{
    if (rc)
    {
        printf("ERROR: %s\nLine %d\nret=%d, errno=%d", string, line, rc, errno);
        fatal_error();
    }
}

pthread_rwlock_t rwlock = PTHREAD_RWLOCK_INITIALIZER;

void *write_thread_entrypoint(void *arg)
{
    int num = (int)arg;

    int rc;
    int count = 0;

    printf("W%d: Getting write lock\n", num);

    while (1)
    {
        rc = pthread_rwlock_trywrlock(&rwlock);
        if (rc == 0)
            break;

        if (errno == EBUSY)
        {
            if (count >= 10)
            {
                printf("W%d: Too many retries\n", num);
                fatal_error();
            }

            count++;
            printf("W%d: Waiting\n", num);
            usleep(100000);
        }
        else
        {
            check_success("pthread_rwlock_trywrlock", __LINE__, rc);
        }
    }

    printf("W%d: Got the write lock\n", num);

    usleep(100000);

    printf("W%d: Unlocking write lock\n", num);

    rc = pthread_rwlock_unlock(&rwlock);
    check_success("pthread_rwlock_unlock\n", __LINE__, rc);

    return (void *)count;
}

void *read_thread_entrypoint(void *arg)
{
    int num = (int)arg;

    int rc;
    int count = 0;

    printf("R%d: Getting read lock\n", num);

    while (1)
    {
        rc = pthread_rwlock_tryrdlock(&rwlock);
        if (rc == 0)
            break;

        if (errno == EBUSY)
        {
            if (count >= 10)
            {
                printf("R%d: Too many retries\n", num);
                fatal_error();
            }

            count++;
            printf("R%d: Waiting\n", num);
            usleep(100000);
        }
        else
        {
            check_success("pthread_rwlock_tryrdlock", __LINE__, rc);
        }
    }

    printf("R%d: Got the read lock\n", num);

    usleep(100000);

    printf("R%d: Unlocking read lock\n", num);

    rc = pthread_rwlock_unlock(&rwlock);
    check_success("pthread_rwlock_unlock\n", __LINE__, rc);

    return (void *)count;
}

int main(int argc, char **argv)
{
    PrintConsole topScreen;
    PrintConsole bottomScreen;

    consoleDebugInit(DebugDevice_NOCASH);

    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(&topScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    cothread_setup_time_slicing_system_counter(600);

    int rc = 0;
    pthread_t thread1, thread2, thread3;
    void *ret1, *ret2, *ret3;

    // Test write lock

    consoleSelect(&topScreen);

    printf("[*] Get write lock\n");

    rc = pthread_rwlock_wrlock(&rwlock);
    check_success("pthread_rwlock_wrlock\n", __LINE__, rc);

    printf("Creating threads\n");

    rc = pthread_create(&thread1, NULL, write_thread_entrypoint, (void *)1);
    check_success("pthread_create\n", __LINE__, rc);
    rc = pthread_create(&thread2, NULL, write_thread_entrypoint, (void *)2);
    check_success("pthread_create\n", __LINE__, rc);

    rc = pthread_create(&thread3, NULL, read_thread_entrypoint, (void *)3);
    check_success("pthread_create\n", __LINE__, rc);

    printf("Holding write lock\n");

    usleep(50000);

    printf("Unlock write lock\n");

    rc = pthread_rwlock_unlock(&rwlock);
    check_success("pthread_rwlock_unlock\n", __LINE__, rc);

    printf("Joining threads\n");

    rc = pthread_join(thread1, &ret1);
    check_success("pthread_join\n", __LINE__, rc);
    rc = pthread_join(thread2, &ret2);
    check_success("pthread_join\n", __LINE__, rc);
    rc = pthread_join(thread3, &ret3);
    check_success("pthread_join\n", __LINE__, rc);

    if (((int)ret1 == 0) || ((int)ret2 == 0) || ((int)ret3 == 0))
    {
        printf("Threads didn't wait: %p %p %p\n", ret1, ret2, ret3);
        fatal_error();
    }

    // Test read lock

    consoleSelect(&bottomScreen);

    printf("\n[*] Get read lock\n");

    rc = pthread_rwlock_rdlock(&rwlock);
    check_success("pthread_rwlock_rdlock\n", __LINE__, rc);

    printf("Creating threads\n");

    rc = pthread_create(&thread1, NULL, read_thread_entrypoint, (void *)1);
    check_success("pthread_create\n", __LINE__, rc);
    rc = pthread_create(&thread2, NULL, read_thread_entrypoint, (void *)2);
    check_success("pthread_create\n", __LINE__, rc);

    rc = pthread_create(&thread3, NULL, write_thread_entrypoint, (void *)3);
    check_success("pthread_create\n", __LINE__, rc);

    printf("Holding read lock\n");

    usleep(50000);

    printf("Unlock read lock\n");

    rc = pthread_rwlock_unlock(&rwlock);
    check_success("pthread_rwlock_unlock\n", __LINE__, rc);

    printf("Joining threads\n");

    rc = pthread_join(thread1, &ret1);
    check_success("pthread_join\n", __LINE__, rc);
    rc = pthread_join(thread2, &ret2);
    check_success("pthread_join\n", __LINE__, rc);
    rc = pthread_join(thread3, &ret3);
    check_success("pthread_join\n", __LINE__, rc);

    if (((int)ret1 != 0) || ((int)ret2 != 0) || ((int)ret3 == 0))
    {
        printf("Unexpected thread waits: %p %p %p\n", ret1, ret2, ret3);
        fatal_error();
    }

    // Cleanup

    rc = pthread_rwlock_destroy(&rwlock);
    check_success("pthread_rwlock_destroy()\n", __LINE__, rc);

    fprintf(stderr, "[TEST] Test passed\n");

    printf("\n\nPress START to exit to loader\n");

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

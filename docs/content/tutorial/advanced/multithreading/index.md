---
title: Multithreading
weight: 4
---

## 1. Introduction

There is a preemptive multithreading system in libnds that applications can use
for different reasons:

- To maximize CPU usage in applications that have a lot of wait loops until some
  event happens.
- To support games in which the rendering code can run at a different frame rate
  than the physics code.
- To allow using libraries that expect a multithreaded environment, like lwIP
  (used in DSWiFi).
- To make it possible to load files from NitroFS or FAT asynchronously. It's
  possible to use DLDI from the ARM7 (and the SD card of DSi consoles can only
  be read from the ARM7). Multithreading makes it possible to let an ARM9 thread
  wait for the ARM7 to finish reading or writing while doing something else in
  the ARM9.

However, multithreading (and, in particular, preemptive multithreading) is
infamous for causing lots of very hard-to-debug issues in applications. Any
application that has more than one user thread needs to be very careful to
protect all shared resources with mutexes or semaphores.

You also need to consider that many parts of libnds aren't thread-safe. For
example, the following things are thread-safe:

- Filesystem read/writes (DLDI, DSi SD and NAND, NitroFS).
- Firmware read/writes.
- libnds audio commands.
- Maxmod and DSWiFi.
- Standard C library functions like `malloc()` and `fopen()` (and variables like
  `errno`).
- In general, anything that involves an ARM9 request to the ARM7 is thread-safe
  because the FIFO system has locks for each channel.

And the following aren't:

- videoGL (including the texture loading code).
- 2D sprite memory allocation code.

## 2. Creating threads

In most cases you just want to create a thread and let libnds deal about the
low-level allocation details. In that case you can use `cothread_create()`:

```c
#include <nds.h>

// A function entrypoint is a function that returns `int` and takes a `void *`
// as an argument.
int my_entrypoint(void *arg)
{
    // When a thread is created with cothread_create() it's possible to pass an
    // argument. This argument is received by the user handler in `arg`, and it
    // can point to anything you want. It can even be an integer value casted to
    // `void *`.

    // ...

    return 0;
}

int main(int argc, char *argv[])
{
    cothread_t id = cothread_create(
                        my_entrypoint,  // Thread user entrypoint
                        (void *)2,      // Pass 2 as argument to the entrypoint
                        0,              // Stack size (if 0, default size)
                        0);             // Flags

    // ...
}
```

You can pass a combination of flags to libnds depending on what you need:

- `COTHREAD_DETACHED`: All memory allocated by `cothread_create()` will be freed
  automatically when the thread ends. If this flag isn't used, you need to call
  `cothread_delete()` after a thread has ended. This is described in more detail
  below in this chapter.

- `COTHREAD_CONTEXT_IN_DTCM` and `COTHREAD_CONTEXT_IN_ITCM`: They tell
  `cothread_create()` to allocate the CPU context in DTCM or ITCM. Normally you
  want to allocate this in DTCM to maximize the context switch speed (the
  context of the main thread is stored in DTCM).

- `COTHREAD_STACK_IN_DTCM` and `COTHREAD_STACK_IN_ITCM`: They tell
  `cothread_create()` to allocate the thread stack in DTCM or ITCM. Ideally you
  want to store the stack of your most active threads in DTCM (the stack of the
  main thread is stored in DTCM).

For example, if you want to create a fast thread that runs for a couple of
seconds alongside the main thread:

```c
cothread_create(my_entrypoint, NULL, 0,
                COTHREAD_DETACHED | COTHREAD_CONTEXT_IN_ITCM | COTHREAD_STACK_IN_ITCM);
```

## 3. Detached and non-detached threads

A non-detached thread runs until completion. When it finishes, the value
returned by the user function is preserved. The user is responsible for getting
this value and cleaning up the resources used by the thread. For example:

```c
cothread_t id = cothread_create(my_entrypoint, NULL, 0, 0);

// The thread runs...

while (!cothread_has_joined(id))
{
    // Do stuff while waiting...
    cothread_yield();
}

int exit_code = cothread_get_exit_code(id);

if (!dothread_delete(id))
{
    printf("Failed to free thread resources\n");
    while (1);
}

printf("The thread finished successfully: %d\n", exit_code);
```

If you don't call `cothread_delete()` after the thread has finished the
application will leak memory.

If you don't care about the exit code, you can just use a detached thread
instead:

```c
cothread_t id = cothread_create(my_entrypoint, NULL, 0, COTHREAD_DETACHED);
```

When it finishes, the threading system will free the resources allocated by
`cothread_create()`.

## 4. Yielding

The main advantage of multithreaded applications is that loops that hang the
application until something happens become opportunities to switch to a
different thread. For example, if the ARM9 asks the ARM7 to read a block from
the SD card, instead of waiting in a loop until the ARM7 has replied it can just
yield and give the opportunity to other threads to do some work. If everything
goes well, when the original thread resumes execution, the ARM7 will have
finished reading the SD card. The result is that the ARM9 been able to do some
useful work instead of waiting in a loop.

You can yield in three different ways:

- `cothread_yield()`: The thread yields, but it doesn't declare any specific
  event to wait for. The scheduling code will resume the thread as soon as it
  gets the chance. This will keep your CPU usage to 100%, so it's only a good
  idea to use this function if you don't expect the code to wait for a long
  time.

- `cothread_yield_irq()` and `cothread_yield_irq_aux()`: The thread yields and
  it goes to sleep until the specified IRQ (or AUX IRQ in the case of ARM7)
  happens. If the IRQ has happened before calling the yield function, the thread
  never goes to sleep. It's possible to specify a combination of IRQs, even
  `IRQ_ALL` if the thread needs to wake up whenever any interrupt happens. A
  very common way to synchronize the application loop to the screen refresh is
  to call `cothread_yield_irq(IRQ_VBLANK)` instead of `swiWaitForVBlank()`.

- `cothread_yield_signal()`: The thread yields and it sleeps until another
  thread sends the same signal ID with `cothread_send_signal()`. Signals with
  bit 31 set are reserved by libnds. Valid values for users are `0x00000000` to
  `0x7FFFFFFF`.

- `cothread_yield_irq_or_signal()`: The thread waits for any of the specified
  IRQs or the specified signal ID. This is useful for threads that can wait for
  a specific event, but need to have a timeout in case the event is never
  received. The interrupt it waits for can be any of the timer interrupts, the
  VBL interrupt, etc.

{{< callout type="error" >}}
Chapter in progress...
{{< /callout >}}

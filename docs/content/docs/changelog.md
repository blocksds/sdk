---
title: 'Changelog'
weight: 6
---

### Version 2.1.0 (2026-12-23)

- libnds:

  - Changes to the system counter:

    - It's now initialized by default in the ARM9 (the developer needs to
      initialize it in the ARM7).
    - The hardware timer used by the counter is now timer 3 insted of 2. Timer 2
      is used for the new system counter tasks system.

  - New task system based on the system counter of libnds.

    - It's now possible to use a single timer to handle an arbitrary number of
      time-based tasks. You can specify the delay for the first occurrence of
      the task. A callback is called, and the value returned from the callback
      is the new delay for the next repetition of the task. The new delay can
      change every repetition of the task, and it can also cancel the repetition
      of the task.
    - It's possible to check if a task is active or not, and to remove them
      manually at any time.
    - Only one hardware timer is used regardless of how many active tasks there
      are (in addition to the system counter).
    - `sleep()` and `usleep()` now use system counter tasks instead of yielding
      without waiting for any interrupt.
    - There are helpers to signal semaphores automatically after the specified
      delay without creating any callback.
    - Using the hardware timers that the system counter and system counter tasks
      use breaks all delay-based functions as well as DSWiFi.
    - A new helper, `initClockIRQSystemTime()` has been implemented. It sets up
      the RTC update routine using system counter tasks instead of dedicating a
      full hardware timer for it.

  - POSIX and C standard threads:

    - The partial implementation of the C standard threads has been completed.
    - POSIX threads have been partially implemented. Non-portable defines and
      functions are missing, and some functions with very niche use-cases have
      been left as placeholders.

  - cothread:

    - `comutex_acquire_timeout()` and `cosema_wait_timeout()` have been
      implemented.
    - `cothread_exit()` is now public, which has the same effect as returning
      from a thread entrypoint function.
    - `cothread_is_detached()` has been implemented.
    - `cothread_send_signal()` now returns `true` if any thread has received the
      signal.
    - Fix mismatch in the prototype of `cothread_create_internal()`, reported by
      @Kuratius.
    - In the assembly mutex and semaphore functions use `adr` instead of `mov`
      to load the return address from `cothread_yield_signal()`. Reported by
      @WarioWare
    - Add function `cothread_send_signal_count()` to send a signal only to a
      specified number of threads that are waiting for it instead of all of
      them.
    - Add function `cothread_setup_time_slicing_system_counter()` to do time
      slicing using system counter tasks instead of dedicating a hardware timer
      for it.
    - Initialize all internal wait settings when yielding for IRQs or signals.
    - Stop using `volatile` internally, it isn't needed.
    - Some functions are now built as ARM to prevent mode switch from ARM
      assembly code.
    - Restore IRQ state in `comutex_acquire()` and `cosema_wait()` instead of
      always enabling them. @WarioWare
    - Fix a memory leak in which the context of a thread wouldn't be freed when
      the thread ended (but the stack would be freed).
    - Make FatFs callback `ff_mutex_take()` time out insted of waiting forever.

  - Other:

    - The `dirent` struct now has custom FAT attr and file size fields to speed
      up code that scans a directory and tries to get the attributes of each
      file. @edo9300
    - Fix value of `MODE_4_3D`. Reported by @jonko0493.
    - picolibc retarget locks have been fixed. Recursive locks are still
      recursive, but non-recursive locks are now non-recursive. Also, disable
      interrupts when doing some steps, and do more error checking in general.
    - `nanosleep()` has been implemented, but it still needs to be improved for
      short waits.
    - Use unified syntax in inline assembly by default.
    - Improve descriptions of data cache functions. @Kuratius
    - Fix range checks for `R_ARM_JUMP24` and `R_ARM_CALL` in `dlopen()`.
      Reported by @Kuratius and @WarioWare.
    - The unused default timer defines have been removed.
    - Silence warning in `dlmalloc` code.

- DSWifi:

  - Refactor lwIP integration code:

    - Switch to use libnds system counter tasks instead of hardcoding a hardware
      timer.
    - Use the system counter of libnds to get the count of milliseconds passed
      since boot instead of dedicating a hardware timer for it in DSWiFi.
    - The documentation has been updated to reflect the changes in timer usage.
    - In DSi, stop calling `Wifi_TWL_Update()` while the WiFI chip is starting.
    - Remove unnecessary lwIP includes in DSWiFi code. There are only a few lwIP
      headers that are thread-safe, so this makes it easier to keep track of
      what is actually used in each C file of DSWiFi.
    - The code that integrates lwIP in DSWiFi now actually respects the
      [documentation of lwIP](https://www.nongnu.org/lwip/2_1_x/multithreading.html).
      IPv6/DHCP6 functions aren't thread-safe, so DSWiFi acquires the lock
      manually. Also, RX/TX handling in the ARM9 is now done in the same thread
      that initializes, updates and deinitializes lwIP.
    - Disable interrupts properly when manipulating mailboxes and fix some other
      errors in them.

  - Other:

    - Add compiler memory barriers to functions that write packets to the RX/TX
      IPC queues.
    - Copy some missing definitions to the `<netinet/in.h>` header from the lwIP
      header.

- Maxmod:

  - Fix memory leak when loading data from a soundbank in the filesystem fails.
    @jonko0493

- mmutil:

  - Add CLI options to override the output format of samples within the limits
    of what the platform supports. For example, it can force all samples in a DS
    soundbank to be saved as ADPCM. @Aikku93

- ndstool:

  - Fix a compiler warning.

- SDK:

  - ARM7:

    - Enable the system counter in the ARM7 core in all examples, tests and
      templates. Also, use a system counter task to increase the seconds count
      in the RTC instead of using a full hardware timer for it.

  - Examples:

    - Add examples of how to use POSIX threads.
    - Add examples of how to use standard C threads.
    - Add examples of how to use system counter tasks.
    - Add examples of using `usleep()` and `sleep().
    - Add `Connection: close` to the GET request of all "get website" examples
      of DSWiFi so that the connection is closed correctly with all servers.
    - Add example of downloading two websites from two different threads with a
      connection that uses SSL.
    - Add an example of a non-SSL server running on a DS with a python client
      that runs on the PC, and an example of a client running on a DS with a
      python server that runs on the PC. They are compatible with each other, so
      you can connect the DS client to the DS server.
    - Add an example of a SSL client running on a DS with a python server that
      runs on the PC.
    - Print information correctly in the example of threads with stacks in ITCM
      and DTCM.
    - Use system tasks to do time slicing instead of a hardware timer.
    - In Mbed-TLS examples use non-blocking sockets.
    - The device I/O example has been updated to show the changes to add FAT
      attributes and file size to the `dirent` struct. @edo9300
    - Rename `cothread/comutex` example to `cothread/mutex` for clarity and add
      a new `mutex_timeout` example that times out if acquiring the mutex takes
      too long.
    - Explicitly initalize all cothread mutexes used in the examples.
    - Add an example of using cothread semaphores.

  - Tests:

    - Add a test for acquiring a cothread mutex with timeout.
    - Fix the description of the `multithreaded_malloc` ROM header.
    - Add a test for all the POSIX mutex types.
    - Add a test for all the standard C mutex types.
    - Explicitly initalize all cothread mutexes used in the tests.
    - In the multithreaded malloc test, remove some declarations already present
      in the headers of libnds.

  - Tutorial:

    - Mention POSIX and standard C threads in the multithreading chapter.
    - The device I/O chapter has been updated to show the changes to add FAT
      attributes and file size to the `dirent` struct. @edo9300

  - Other:

    - In the Makefiles of all libraries, append `CFLAGS` specified at the top of
      the Makefile after the default `CFLAGS` to allow users to override default
      settings.
    - Prevent some potential compiler optimizations by adding options `-fwrapv`
      and `-fno-strict-aliasing` to some libraries. Reported by @19tracks

### Version 2.0.2 (2026-12-07)

- libnds:

  - Multithreading:

    - The code no longer enables IRQs in CPSR when resuming a thread. Instead,
      it restores the previous value in CPSR. This fixes hangups when the CPU
      jumped to the IRQ vector the same cycle CPSR.I was set to 0. The global
      IRQ dispatcher assumed that it could only be 1 so the context restore code
      forced it to 0 when loading the context of the next thread. The new code
      behaves as expected even if CPSR.I is 1 when entering the global IRQ
      dispatcher.
    - Yield functions now restore the value of CPSR.I when they return. If IRQs
      were disabled when yield is called, they will be disabled when it returns.
    - All code that disabled IRQs right after yielding has been updated to not
      do it every iteration.

  - FIFO:

    - Turn some error checks in FIFO lock helpers into asserts. The behaviour on
      error was buggy, and it isn't supposed to ever happen.
    - In the FIFO processing thread check if there are new messages available in
      the RX hardware queue before yielding.
    - Improve logic of `fifoCheck*()` functions to only wake up the FIFO
      processing thread as a retry mechanism instead of doing it always.
    - Use signals in FIFO system to wake up threads that are waiting for new
      messages instead of waiting for interrupts. It's possible that a message
      becomes available without triggering an IRQ if it was already in the
      hardware RX queue.

  - Other:

    - Add a `nop` in the global IRQ dispatcher after accessing user registers
      from IRQ mode.
    - Stop enabling interrupts before calling `exit()` and let `exit()` do it by
      itself if needed.
    - Make `tscReadTemperature()` thread-safe.
    - Explicitly remove `itcm` section from some functions on the ARM7. This is
      just cleanup as it is ignored.

- SDK:

  - Tutorial:

    - Update multithreading chapter to reflect the new changes related to
      interrupt handling.

  - Tests:

    - Use debug build of libnds in FIFO full test.

### Version 2.0.1 (2026-12-05)

- libnds:

  - Avoid polluting the global namespace with dlmalloc mspace symbols. @asie
  - Turn asserts in cothread code into libnds crashes to give more context about
    the error to the user.
  - Fix an outdated message that mentioned that multithreading isn't enabled in
    the ARM7. @edo9300

- SDK:

  - Increase size of the default user IRQ stack from 512 to 2048 bytes.

### Version 2.0.0 (2026-12-04)

- libnds:

  - Lots of changes in the multithreading code:

    - The cooperative multithreading system has been heavily modified and
      turned into a preemptive multithreading system. This can break code that
      was using cooperative threads because now it's needed to be more careful
      about shared resources. Single-threaded applications will likely work just
      like before. Applications that only used multithreading for DSWiFi won't
      be affected either.
    - Some services provided by libnds are thread-safe (filesystem access,
      `malloc()`), but others aren't thread-safe (videoGL).
    - Multithreading is now enabled in the ARM7 as well.
    - Context switches now preserve the full CPU context of a thread instead of
      just `r4-r11` and `lr`. Restoring thread contexts requires a temporary
      switch to CPU abort mode.
    - The scheduler function has been removed. All of the code that used to be
      in the scheduler is now done in different places, and thread context
      switches happen directly from thread to thread, which is much faster.
      Also, we no longer need a stack for the scheduler, so the `main()` thread
      can use all of the user stack.
    - Thread contexts and stacks can now be allocated in DTCM or ITCM. Use flags
      `COTHREAD_CONTEXT_IN_DTCM` and `COTHREAD_STACK_IN_DTCM`, for example.
    - A new sleep thread has been added. It's a thread with a valid thread local
      storage that never yields for an interrupt or a signal, and its purposes
      are to put the CPU to sleep mode, and to clean the resources used by
      detached threads that have ended (the resources can only be cleaned from a
      thread, and they can't be cleaned from the thread as it ends).
    - Thread priorities are now supported. The highest priority is 127 and the
      lowest one is -128. The `main()` thread starts with priority 0. The
      priority of a thread can be changed with `cothread_set_priority()`, and
      new threads can be created with a predefined priority with
      `cothread_create_priority()` and `cothread_create_priority_manual()`.
      Threads created with `cothread_create()` and `cothread_create_manual()`
      inherit the priority of the parent thread.
    - Debug builds of libnds add canary values to the top and bottom of the
      stack of all threads. They are checked whenever a thread yields or is
      preempted by the global IRQ dispatcher.
    - Threads are always resumed with `CPSR.I = 0`, regardless of its original
      value.
    - It is no longer possible to yield if `IME` is 0.
    - Function `cothread_setup_time_slicing()` has been added. It sets up a
      timer to cause threads to be preempted regularly. Note that this isn't
      required at all for libnds or DSWiFi to work well, and it may be
      counter-productive to have a high frequency of preemptions (context
      switches take some time).
    - The code now keeps track of IRQs that are handled but haven't waken up
      any thread. The next time a thread yields to wait for one of the pending
      IRQs, it is resumed right away.
    - The multithreading code no longer relies on the coroutine helpers of
      `ndsabi`.
    - The `cothread_info_t` struct has been heavily modified, and it now holds
      the full CPU stack of a thread when it isn't active.
    - Some scheduling-related variables have been moved from ITCM to DTCM.
    - The new scheduling code has a priority list of active threads, and it
      always runs the first thread in the list (which has the highest priority).
      There's also a list of threads that are waiting for IRQs or signals, and a
      list of threads that have just ended and are waiting to be freed.
    - Some scheduling-related functions have been moved to ITCM.
    - Mutex and semaphore helpers have been improved to work in a preemptive
      multithreading system. Also, they have been rewritten in assembly to
      improve their performance, and they have been moved to ITCM in ARM9
      builds.
    - NitroFS and FatFs disk I/O have been improved to be thread-safe with
      preemptive threads, not just cooperative threads.
    - Yield functions no longer work from IRQ handlers, they simply return.
    - FIFO interrupts are no longer disabled in the ARM7 when handling SDMMC
      requests from the ARM9. It isn't needed anymore because all FIFO requests
      are handled sequentially, even if they get interrupted.

  - Interrupt handling has received a few changes:

    - When leaving a non-nested IRQ, the global interrupt dispatcher saves the
      context of the currently active thread and it switches to the next thread
      (which is the active thread with the highest priority). This allows
      high-priority threads to be waken up by an IRQ and to preempt low-priority
      threads. This is useful for processes that are less timing-critical than
      an IRQ handler, but that need to happen whenever there's an IRQ. For
      example, the FIFO system and DSWiFi need to handle messages as they are
      received, but they shouldn't be handled from an IRQ handler because it can
      take a while to finish.
    - IRQ user handler stacks are now unified. Previously, IRQs were handled in
      the stack of whichever thread was active at the time. Now, the global IRQ
      dispatcher switches to CPU undefined mode and it uses its stack as user IRQ
      mode stack. You can change the default size of the stack by adding this to
      the Makefile: `LDFLAGS := -Wl,--defsym,__irq_user_stack_size=2048`
    - Thanks to the new unified IRQ stacks, threads only need to allocate a
      stack big enough for what the threads do. Previously, all threads needed
      to have a stack big enough to also handle IRQs (and potentially nested
      IRQs, which made the situation worse).
    - CPU IRQ mode stack is still used, as it is required to nest IRQ handlers.
      However, preemptive multithreading is more robust than nested IRQs, so it
      should be used whenever possible.
    - The global IRQ dispatcher now checks if `IME` is 0 at the beginning of the
      dispatcher. In real hardware it takes a small number of cycles for IRQs to
      be disabled from the point `IME` is set to 0, and the global IRQ
      dispatcher can't handle this corner-case.
    - Debug builds of libnds add canary values to the top and bottom of the IRQ
      user stack. They are checked before returning from the global interrupt
      handler.
    - `IME` is no longer preserved in the global interrupt dispatcher between
      different levels of nesting. It's simply set to 1 before leaving the
      dispatcher (because it was necessarily 1 when the dispatcher was called).
    - `IME` is set to 0 in `irqInit()` in case it wasn't already 0.

  - New dynamic memory allocators for DTCM, ITCM and Slot-2 RAM:

    - Added defines `DTCM_START`, `DTCM_SIZE`, `DTCM_END`, `DTCM_HEAP_START` and
      `DTCM_HEAP_END` (and the same for ITCM).
    - New DTCM and ITCM allocators have been added. They use the same code as
      regular `malloc()` and `free()`. For example, three new functions are
      `dtcm_calloc()`, `itcm_alligned_alloc()` and `dtcm_mallinfo()`.
    - Slot-2 RAM allocators have also been added (for example,
    `slot2_malloc()`). @asie
    - DTCM has been reorganized. `__dtcm_data_size` is now mandatory. It
      defaults to 4096 bytes (some of it is used by the FIFO and sleep threads).
      Whatever is left after all static DTCM allocations is used as DTCM heap.
      Add the following to the Makefile if you want to change the default value:
      `LDFLAGS := -Wl,--defsym,__dtcm_data_size=8192`
    - There are new error callbacks for `dlmalloc()` in debug builds.

  - ITCM location change:

    - ITCM has been moved from `0x1000000` to `0x1FF0000` to keep it closer to
      main RAM. There's still a small gap between ITCM and main RAM so the MPU
      will still catch ITCM overflows and main RAM underflows.
    - Thanks to this change, the `long_call` attribute isn't needed in ITCM
      functions anymore. This makes the cost of calling a function in ITCM the
      same cost as calling a function in main RAM.
    - `__aeabi_read_tp` has been moved to ITCM.

  - FIFO system changes:

    - User FIFO callbacks now run from inside a thread instead of running from an
      IRQ handler, so it is possible to use thread-local storage (functions like
      `malloc()` are now allowed). They can also be preempted, like any other
      thread.
    - Many places used to read the RX hardware queue as a way to refresh the
      list of received blocks. Sometimes, they even called FIFO user callbacks.
      This has been replaced by requests to wake up the new FIFO processing
      threads, which is less error prone, and it makes all FIFO callbacks to run
      from the same thread every time.
    - The code (for example, `fifoInternalSend()`) has been simplified in many
      places, which should make it more robust.
    - The IRQ setup code now runs completely inside a critical section with
      IRQs disabled.

  - Other:

    - Improve the way `isHwDebugger()` and the crt0 detect debugger console
      units. @edo9300
    - `__libnds_exit()` has been removed. When the main thread exits, `exit()`
      is called directly instead of `__libnds_exit()`.
    - `reduceHeapSize()` is now only available in the ARM9. It didn't work in the
      ARM7 anyway.
    - The ARM9 sprite allocation code is now thread-safe.
    - There are new helpers to enable and disable interrupts using CPSR. They
      are meant to be used internally by libnds. Developers should generally use
      `enterCriticalSection()` and `leaveCriticalSection()`, which use `IME`.
    - `sleep()` has been optimized to yield for a timer IRQ instead of doing a
      plain yield.
    - Add a new `malloc.h` header to libnds so that the definitions match the
      ones of dlmalloc in the ARM9. In the ARM7 it uses `#include_next` to
      include the picolibc header (the ARM7 uses the default `malloc()` of
      picolibc).
    - Add warning to documentation of `DC_InvalidateAll()`.
    - Clamp volume in ARM7 volume macros.
    - Silence a warning in `dirent.h` caused by `#include_next`.

- DSWiFi:

  - In the ARM9, the code that used to run inside `Wifi_Update()` now runs
    inside a thread, even in local multiplayer mode. This means that user WiFi
    packet handling callbacks now run from a thread and they can use `malloc()`,
    `printf()` and any other function that requires thread-local storage.
    However, they can now be preempted.
  - Most of the ARM7 code has been moved to its own thread. This thread is waken
    up by the FIFO handler (instead of the FIFO handler running the code). At
    the moment, this thread isn't very optimized for preemptive multithreading
    (it's just the previous code with very big sections with IRQs disabled), but
    it is thread-safe.
  - Update documentation to mention that user handlers can now call `printf()`
    and other functions that use TLS.

- LibXM7:

  - In the ARM7, use a thread to play the song instead of doing it in an
    interrupt handler.

- Maxmod:

  - Small refactor to a `switch()` statement to silence warnings.
  - Always enable pan/pitch envelopes in instruments in devkitPro compatibility
    mode.
  - Always stop modules and jingles before playing new ones.
  - In the ARM7, use a thread to process effects, songs and messages from the
    ARM9 instead of doing it in the IRQ handler and the FIFO message callback.

- mmutil:

  - Add CLI options for the new resampling features introduced in Version
    1.25.0. @Aikku93

- SDK:

  - ARM7:

    - The default ARM7 core has been updated for the new changes in DSWiFi.
      All calls to `Wifi_Update()` have been removed because it doesn't do
      anything anymore.

  - crts:

    - Enable multithreading in the ARM7 crt0.
    - Force ARM9 user stack below DTCM static data. `__dtcm_data_size` now has a
      default value and it can't be set to 0 to recover the old mapping (where
      DTCM static data could be corrupted when the main thread stack grew).
    - ITCM has been moved from `0x1000000` to `0x1FF0000`.
    - Make the ARM9 tell the ARM7 if the console is a debugger. @edo9300
    - Add new statically-allocated space for the TLS of sleep and FIFO message
      processing threads. This has been done in both the ARM9 and ARM7.
    - The scheduler stack has been removed now that libnds doesn't have a
      specific scheduler context.
    - A new user IRQ stack section has been added. The crt0 configures the
      undefined stack pointer to use this new section. This is now used as stack
      for user IRQ handlers. Its size can be adjusted by changing the size of
      `__irq_user_stack_size`. It defaults to 512 bytes.
    - The crts now expect `cothread_start()` to never return. `__libnds_exit()`
      no longer exists, and the thread exit code calls `exit()` directly.

  - Examples:

    - Update multithreading examples to work with preemptive multithreading.
    - Add example of allocating the stack and context of new threads in DTCM or
      ITCM.
    - Improve the multithreading `sync_to_vbl` example.
    - Update WiFi local multiplayer examples to use `printf()` now that TLS is
      allowed in WiFi packet handlers.
    - Improve the `filesystem/async_loading` example. Don't use a shared buffer
      between all threads as temporary storage. Add critical sections when
      printing to the console so that the output isn't corrupted. When using
      DLDI to access NitroFS, let users select ARM9 or ARM7 DLDI modes.
    - Add new examples of using detached threads, and threads with different
      priorities.
    - Fix text rendering in the FIFO stress test example.
    - Build all multithreading-related examples with the debug version of libnds
      to detect potential issues.
    - Modify ncurses example to make it thread-safe. It is no longer possible to
      resize the font while ncurses is running. To do that safely we would need
      to implement signal `SIGWINCH`, which is too much effort for a superfluous
      feature such as resizing the font.

  - Tests:

    - Add test for DTCM/ITCM allocators.
    - Add test for Slot-2 RAM allocator. @asie
    - Add test that uses `malloc()` with preemptive multithreading to ensure
      that it's thread-safe.
    - Use new DTCM start/end defines in the heap bounds test.
    - Removed the `wait_for_irq` test. This test was broken with the changes to
      remove the thread scheduler, and it wasn't very useful as it wasn't clear
      what it was meant to do.
    - Add a new test to verify that nested interrupts work.
    - Build all multithreading-related tests with the debug version of libnds to
      detect potential issues.
    - The `dtcm_fixed_size` and `mem_regions` tests have been fixed to work with
      the new changes to the layouts of DTCM and ITCM.
    - The `mpu_code_regions` and `mpu_regions` tests have been updated for the
      new location of ITCM.
    - Some automated tests have been updated.

  - Docs:

    - Update the explanation of DTCM stack and static variable placement.
    - Update updating guide with information about the changes introduced in
      Maxmod in version 1.25.0 and the new preemptive multithreading system.
    - Update the debugging guide with more information about what debug builds
      of libnds do.
    - The memory map page has been updated to reflect the changes to ITCM.
    - The documentation about the exit-to-loader protocol has been updated.

  - Tutorial:

    - Create new chapter about multithreading.
    - Improve interrupts chapter with explanation about nested interrupts and
      how to modify the size of the IRQ stacks and how to enable IRQ stack
      canaries.
    - Update the memory management chapter to mention the DTCM/ITCM/Slot-2
      heaps. Also, update the explanation about how static variables and the
      main thread stack are allocated in DTCM.
    - Mention some common issues with IRQ handlers in the IRQ chapter.
    - Add a warning about invalidating data cache in the DMA chapter.

### Version 1.25.0 (2026-11-05)

- libnds:

  - Add workaround for NAND initialization in no$gba. @edo9300
  - Reintroduce device list support in no$gba. @edo9300
  - Simplify the `is_nocashgba()` check to make it faster. @edo9300
  - Simplify the no$gba check in `SDMMC_readSectorsCrypt()`. @edo9300
  - Workaround for no$gba to use multi-block writes in SDMMC. @edo9300
  - Check the value of `__STDC_VERSION__` correctly.
  - Fix crash when using filesystem functions with invalid file descriptors
    (like `close(-1)`). Reported by @alejo7797.
  - Rework the way threads store their current wait status. Threads can now wait
    for a mask of IRQs instead of a single IRQ, and they can also wait for
    events and IRQs at the same time (so that either an IRQ or an event wakes up
    the thread).
  - Improve the way DSi mode and debugger units are detected so that it works if
    the upper BIOS is unlocked or not, or if the `SCFG` registers aren't
    available. @edo9300

- DSWiFi:

  - Mention that there may be hangs in `Wifi_InitDefault()` if the ARM7 core
    doesn't have support for DSWiFi.
  - Prevent `Wifi_Update()` from being nested, which can cause issues.
  - Fix mixmatched definitions in picolibc's and DSWiFi's `poll.h`. DSWiFi now
    uses the definitions from picolibc. @alejo7797
  - Fix potential infinite loops in `sys_arch_mbox_fetch()` and
    `sys_arch_sem_wait()`. The threads waited for events to happen, but that
    meant that the timeout was never checked unless the event happened. The
    loops now wait for the events they did before, but now they are also woken
    up by the timer interrupt that increases the millisecond counter of DSWiFi.
    This way the thread can check regularly if there has been a timeout.

- Maxmod:

  - GBA:

    - Add a version of the mixer in C. This isn't meant to be used by real
      applications, it's meant to be used as documentation, to understand how
      the assembly mixer works, and as base to port Maxmod to other platforms.
    - `mmFrame()` has been modified to improve jingle playback. Previously, tick
      events in jingles were only updated with a 60 Hz resolution (once per
      frame). With the new code, ticks are handled the same way for the main
      song and the jingle.
    - The values of `mmModuleCount` and `mmSampleCount` are set to 0 in
      `mmEnd()`.

  - NDS:

    - If `mmInitDefault()` is called, it keeps an open `FILE` pointer to the
      soundbank instead of saving the path to the soundbank and opening/closing
      it every time the application needs to load data, which increases speed.
    - Fix reverb disable and stop functions. It wasn't possible to stop the
      effect completely, only enable it.

  - A new "Headless" platform has been added.

    - This is a generic platform that doesn't output sound on any specific audio
      device, it can only save samples to a user-provided buffer. The user is in
      charge of providing the buffer to the audio hardware (if any).
    - This platform allows arbitrary sample rates.
    - The main header for this platform is `maxmod_headless.h`.
    - There's a new section in the documentation for this platform.
    - It has been used to create a new WAV renderer tool.

      - This tool takes a soundbank as input and generates a WAV file with the
        requested song of the soundbank.

    - There's a new demo application that uses headless Maxmod with SDL3.

      - This application can run in any platform supported by SDL3.
      - The new CMake build system created for this demo has been tested on
        Linux and with Emscripten (to generate a WASM binary that can run on web
        browsers).
      - This demo shows the name of modules and samples on the screen.

  - A new test suite has been added.

    - The tests are integrated in the CMake files with CTest, but they rely on
      some external shell scripts too.
    - The MOD test files have been taken from [UMOD Player](https://codeberg.org/SkyLyrac/umod-player)
      with some modifications to work with Maxmod. Then, they have been adapted
      to test S3M, IT and XM as well.
    - A new WAV comparison tool has been added to the repository. It reports the
      time ranges that don't match (in seconds) instead of just reporting
      "mismatch", like `diff`.
    - There are two scripts that can be used to generate WAV files from all the
      files in a folder and save them as reference and, after making changes to
      Maxmod, to re-generate the WAV files and compare them with the original
      files to detect any changes.

  - MSL file (soundbank) changes:

    - MSL files (soundbanks) now can have a dictionary of song and sample names.
      There are new functions to read the dictionary of samples and modules that
      can be added to soundbanks. Functions `mmGetSampleIdByName()` and
      `mmGetModuleIdByName()` can determine the ID of of a song or sample from
      their original file name, and functions `mmGetSampleNameById()` and
      `mmGetModuleNameById()` can get the file name from their IDs.
    - Compatibility break: Expand size of some fields in the MAS file header to
      fit all possible values supported by XM files. This is a breaking change
      with the old format, still used by devkitPro's `mmutil`. If needed, Maxmod
      can be built defining `MM_MMUTIL_DEVKITPRO_COMPAT` to assume that files
      use the old format. This doesn't affect anyone using mmutil and Maxmod
      from BlocksDS, only people using old versions of mmutil.
    - The type of `sampleTable` in the `msl_head` struct has been fixed. It
      isn't a pointer, it's an offset.

  - There are a few small changes to make Maxmod work in 64-bit platforms:

    - Use `uintptr_t` to cast from pointers to integers so that the code can be
      built for 64-bit platforms.
    - Mark the `msl_head_data` struct as packed to fix its size in 64-bit
      platforms.
    - Use `stdint.h` types to define the types in `mm_types.h` to ensure that
      they have the right size in all platforms. This will cause some warnings
      in user code that uses `printf()` to print `mm_word` variables (and other
      types).
    - New static asserts have been added to check the size of all MAS and MSL
      struct definitions and ensure that it doesn't change accidentally.

  - Documentation changes:

    - The documentation has been reorganized. All common sections have been
      deduplicated. If there are functions that behave differently in different
      platforms, there are warning and notes about it.
    - The documentation now has a page of unsupported features of all supported
      formats.
    - Added enums of sound effect IDs used in MAS files.
    - Added enums of all possible waveform types used in MAS files.
    - Clarify the meaning of all MAS module header flags.
    - Document the limit of MSL sample IDs. It is a 16-bit value that can't be
      `0xFFFF`, which has a special meaning.
    - `mmEffectExt()` has been removed from the header, it didn't exist.

  - General changes:

    - Modify the `mm_sound_effect` so that platforms other than the DS can play
      MAS files as sound effects. Previously, it relied on the fact that main
      RAM on DS starts at `0x2000000`. The new code checks whether the sample
      pointer is `NULL` or not, which works in any platform.
    - Protect the code against multiple calls to `mmInit()` and `mmEnd()`. Now,
      `mmInit()` only works if Maxmod isn't initialized, and `mmEnd()` only
      works if Maxmod is initialized.
    - Clamp maximum sound effect volume to 255.
    - If a module isn't being played, don't allow to modify the position of the
      module with `mmSetPositionEx()`, `mmSetPosition()` or `mmPosition()`.
    - Fix Note Delay effect when the parameter is higher or equal than the speed
      of the playback.
    - Add support for setting the tempo and pitch of jingles, not just the main
      song.
    - Return error codes from functions `mmStart()`, `mmJingleStart()`,
      `mmEffectVolume()`, `mmEffectPanning()`, `mmEffectRate()`,
      `mmEffectScaleRate()` and `mmEffectRelease()`, except for NDS mode from
      the ARM9.
    - Support playing sound effects from samples outside of soundbanks in all
      platforms, not just NDS. To do it, set the field `sample` of struct
      `mm_sound_effect` to point to the sample, then call `mmEffectEx()`.
    - Set Vibrato Waveform and Set Tremolo Waveform effects now work for
      MOD/S3M/IT/XM. The retrigger/continue modes of XM/MOD are supported.
    - Add support for the new envelope enabled/disabled flags in MAS files for
      panning and pitch instrument envelopes.
    - Fine pattern delay now works in S3M/IT/XM.
    - All common functions have been deduplicated from the platform headers.
      They are now in `maxmod_common.h`.
    - There were many `#ifdef` in common code to handle different plaforms in
      different ways. This code has been moved to platform code so that the
      result is easier to understand, and to make it easier to support other
      platforms to Maxmod.
    - The global pitch and tempo variables have been renamed for clarity. They
      don't affect jingles, so they should clarify that they only affect the
      main song.

  - S3M:

    - Fixed the global volume effect `Vxx`.
    - Added support for tremor effect.
    - Volume slide `DF0` is now applied all ticks instead of ignoring tick 0.

  - XM:

    - The tremor effect `Txx` has been enabled and fixed. It was partly broken
      during the translation from ASM to C, but the original ASM was broken too.
      The new code behaves like in OpenMPT.
    - The volume command `uxx` (set vibrato speed) now doesn't update the
      vibrato effect, as expected by FastTracker 2.
    - Fix volume command porta to note (`g0x`).

  - IT:

    - Fix volume command vibrato effect (`h0x`). It was broken during the
      translation from ASM to C, but the original code used to set the speed
      instead of the depth anyway.
    - Fix volume command portamento up/down (`e0x`, `f0x`).
    - Fix volume command porta to note (`g0x`).
    - Fix crash when a "note fade" (`~~`) is found in the note column.
    - Add support for the panning/pitch envelope enable/disable effects (`S79`,
      `S7A`, `S7B` and `S7C`).
    - Volume slide `DF0` is now applied all ticks instead of ignoring tick 0.

- mmutil:

  - General:

    - The project has migrated from C to C++. This has caused several warnings,
      which have also been fixed.
    - Now it's possible to embed a dictionary that lists all the names of
      modules and samples and their IDs. This can be used at runtime instead of
      the definitions header. In some cases, it isn't even possible to use the
      header, so this is an alternative. It is disabled by default, and it can
      be enabled with `-D`.
    - The code now supports different functions to resample waveforms (nearest,
      linear, cubic, sinc). They aren't exposed to users currently (it still
      uses nearest). @aikku93
    - The text now uses ANSI color. Warnings are yellow, errors are red, verbose
      messages are cyan. Color can be disabled by using the `NO_COLOR`
      environment variable, defined [here](https://no-color.org).
    - The formatting of verbose output tables has been improved. This was hidden
      behind a `SUPER_ASCII` flag, which has been removed to simplify the code.
    - A new "extra" log level mode has been added after "verbose". Run `mmutil`
      with `-v -v` to enable it.
    - A new option has been added to skip the "overwrite?" prompt that appears
      if the output file already exists. Using option `-y` will overwrite the
      file without asking for confirmation.
    - Warn about songs without instruments, samples or patterns.
    - Improve parser of command line arguments. It's now possible to split the
      option (`-o`, `-h`, `-p`) from the argument.
    - `-pN` is still supported (for `N` between 0 and 9), but the new `-p
      panning` option supports decimal and hexadecimal values between 0 and 255
      for more flexibility.
    - Added enums of sound effect IDs used in MAS files.
    - Added enums of all possible waveform types used in MAS files.
    - Optimizations to the code that fixes samples (and sample loops). @aikku93
    - Process all samples as 16-bit to simplify the code. Also, reorganize the
      code that loads samples from modules and WAV files to simplify the code.
      @aikku93
    - Reorganize code that decides whether a sample has to be compressed or not.
      This fixes converting WAV files to MAS. Maxmod only supported playing RAW
      MAS samples in DS mode, and DS mode supports compression in hardware mixer
      mode, so the code assumed WAV files were only converted to MAS format if
      they were going to be played on a DS.  Recent changes to Maxmod also allow
      other platforms to do it, so this patch fixes them. @aikku93
    - Fix ADPCM encoding, fixing bugs and improving the search step of the
      compression algorithm. @aikku93
    - Detect overflows in the number of samples being saved to a soundbank. The
      maximum number of samples is `0xFFFF` (an ID of `0xFFFF` has a special
      meaning).
    - Make sure that option `-z` always saves a compressed sample. This option
      is only useful to debug the IMA-ADPCM compression code of mmutil.
    - Update the NDS and GBA test ROMs.

  - MSL file (soundbank) changes:

    - Expand size of some fields in the MAS file header to fit all possible
      values supported by XM files. Like Maxmod, mmutil can be built with
      `MM_MMUTIL_DEVKITPRO_COMPAT` to generate files with the old format. In
      that case, it will crash with an error message if any song uses values
      that are too big to fit.
    - The version number has been increased from `0x18` to `0x19`, but only if
      `MM_MMUTIL_DEVKITPRO_COMPAT` is not defined.

  - Module files:

    - Add support for tremolo and vibrato waveform commands for MOD, XM, S3M and
      IT formats. A warning is printed when the waveform type is over the limit
      of each file format.
    - Samples of module files that start with `#` were added to the definitions
      header like sound effects. This wasn't in the documentation, and it has
      been added now.
    - Add warnings for all unsupported MOD, S3M, IT and XM effects.
    - If Pattern Loop is found in a pattern without a previous Pattern Loop
      Start, print a warning.
    - In verbose mode, show messages whenever sound event effects are found in a
      song.
    - Warn about portamento up/down effects in MOD/XM files that are clamped to
      make room for fine and extra fine portamento effects defined in S3M/IT.
    - Fix sample auto vibrato in XM and IT files.
    - Warn about potentially problematic speed effects, and remove effects that
      set the playback speed to 0.
    - Handle corner cases in Sample Offset effects correctly in MOD, XM, S3M and
      IT. The behaviour isn't the same in all formats.
    - Warn if unsupported note values are found in the note column. Note fade
      (IT files) isn't supported, so this warning also warns about them.
    - Add new flags to MAS files for instruments to support panning and pitch
      envelope default enabled/disabled setting. This was already present for
      volume envelopes, but not for panning and pitch envelopes.
    - Fail when converting songs with more channels than `MAS_MAX_CHANNELS`
      (32). This is a hard limit of the MAS format.
    - Print error messages and clamp songs that have more pattern orders than
      `MAS_MAX_PATTERN_ORDERS - 1` (199). This is a hard limit of the MAS
      format.

  - MOD:

    - Warn about `Cxx` (set volume) effects over `C40` and clamp them to `C40`.
    - Warn about `Dxx` jumps to values over 63 and convert them to `D00`.
    - Fix samples that loop and a loop end point that is different from the
      sample end. mmutil now appends the looping part of the sample to the end
      of the sample and adjusts the loop points so that the sample can be played
      back the same way as in S3M/XM/IT. This increases the size of the
      soundbank, but it's required to play the sample correctly.
    - Invalid volume slides with effect `Axy` are now handled correctly (`5xy`
      and `6xy` were already handled correctly). A warning is printed if any of
      them are detected.

  - XM:

    - Emulate FastTracker 2 bugs in panning slide commands in the volume column
      so that Maxmod doesn't need to spend CPU cycles doing it.
    - Fix "continue" in Fine Portamento Up/Down (`E10`, E20`) and Extra Fine
      Portamento Up/Down (`X10`, X20`).
    - Warn about `Cxx` (set volume) effects over `C40` and clamp them to `C40`.
      Warn about `Gxx` (set global volume) effects over `G40` and clamp them to
      `G40`.
    - Warn about `Dxx` jumps to values over 63, not supported by FT2.
    - Warn if a `E60` isn't eventually followed by a `Dxx` in the same pattern.
      `E60` has a bug that can only be avoided by using a `Dxx` in the same
      pattern.
    - Non-standard fine pattern delay (`X6x`) is now supported.
    - Support patterns of up to 1024 rows (the maximum supported by the format).
    - Support stereo samples (they are converted to mono by removing the right
      channel).
    - Invalid volume slides with effects `5xy`, `6xy` and `Axy` are now handled
      correctly. A warning is printed if any of them are detected.

  - IT:

    - Detect the sample compression type correctly. Previously, files with
      `cmwt != `0x0215` (for example, `0x0216`) would be assumed to use
      compression `0x0214`, which isn't necessarily true. The new check is the
      one used by trackers like OpenMPT, and it has been tested with mono and
      stereo samples.
    - Show a warning when converting IT files with "old effects" flag enabled
      because Maxmod ignores it and it may help debug playback issues.
    - Show a warning if samples with sustain loop are detected. Sustain loop
      isn't supported.
    - Print warnings when unsupported instrument features are found, and when
      unsupported sample types are found.
    - Export the default instrument panning and pitch envelope enabled/disabled
      status.
    - Clarify the code that sets the default panning of instruments and samples.
    - Support patterns of up to 1024 rows (the maximum supported by the format).
    - Support all values of the channel panning setting. Muted channels are now
      ignored as expected, and channels marked as surround cause a warning and
      are treated as center panning.
    - Warn about `Vxx` (global volume) effects over `V80` and ignore them. Warn
      about `Mxx` (set channel volume) effects over `M40` and ignore them.
    - Invalid volume slides with effects `Dxy`, `Kxy`, `Lxy`, `Nxy` and `Wxy`
      now cause a warning to be printed (but they were already handled
      correctly).

  - S3M:

    - Show error messages (but don't exit) if Adlib instruments are used in the
      file.
    - Fix overflow in effect `Xnn` (set panning) that caused `X80` (fully
      right) to be treated as `X00` (fully left).
    - Fix effect `Cnn` (pattern break) when the destination row is higher than
      the limit (63). Now it's ignored, as expected.
    - Warn about `Vxx` (global volume) effects over `V40` and ignore them. Warn
      about `Mxx` (set channel volume) effects over `M40` and ignore them.
    - Print a warning when converting S3M files with "amiga limits" flag
      enabled.  It is currently ignored, and implementing it requires changes to
      some effects as well.
    - Convert `SD0` (note delay) to `v00`. In MOD/XM/IT it causes the note to be
      heard, but it stays silent in S3M. The fix is done in mmutil to simplify
      the code in Maxmod.
    - Support stereo samples (they are converted to mono by removing the right
      channel).
    - Invalid volume slides with effects `Dxy`, `Kxy`, `Lxy`, `Nxy` and `Wxy`
      are now handled correctly (they used to be ignored, like in IT files), and
      they now cause a warning to be printed.

  - WAV:

    - Improve RIFF parser. Chunks need to be aligned to 16 bits, which wasn't
      enforced before. This caused the loop information of some files to be
      ignored.
    - Improve error messages when a WAV file has an unsupported format, and show
      it even outside of verbose mode. Show warnings and verbose messages when
      unknown chunks are found.
    - Print loop information in verbose mode.

- grit:

  - Fix check that prevented maps with the maximum number of tiles to be
    converted. This issue was pressent since version 1.16.0. Reported by
    @copyrat90 and @GValiente.
  - Add clarification about why tile with index 0 must always be empty: so that
    the edges of backgrounds are transparent when the image doesn't cover it
    completely.
  - Remove FreeImage license file and duplicated GPLv2 license file.

- ndstool:

  - Check the value of `__STDC_VERSION__` correctly.

- SDK:

  - picolibc has been updated. @asie
  - Add `-z noexecstack` to the `.specs` files to fix a linker warning about
    having an executable stack.
  - In the default ARM9-only makefiles, add `-D` to `mmutil` invocation when the
    soundbank is saved to NitroFS. This adds the names of samples and modules to
    the soundbank.
  - In the default makefiles use separate options with `mmutil` for `-o` and
    `-h` for clarity.
  - Update the crt0 to work with the new way the way DSi mode and debugger units
    are detected in libnds. @edo9300

  - Tests:

    - Added a note to the release process guide about which tests to run on
      no$gba and DeSmuME.
    - Fix inverted directory condition in `tests-setup-environment.sh`. @asie
    - Fix some scripts that generate filesystem images. Reported by @asie.
    - Add a test to ensure that the dictionary of names of samples and modules
      works as expected.
    - Adjust wait times of some automated tests so that they pass again.
    - In the heaps bound test, show if the console is a debugger unit or not
      (which is important to know what the limits of the heap should be), and
      get the location of DTCM from linker symbols instead of hardcoded values.

  - Tutorial:

    - Mention how to use the new Maxmod soundbank dictionary when using a
      soundbank from NitroFS.
    - Add error checks to Maxmod section.
    - Discourage users of GL2D from drawing tiled backgrounds with GL2D, and
      suggest them to use the 2D hardware instead.
    - Mention that hangs in `Wifi_InitDefault()` may hang if the ARM7 core
      doesn't have support for DSWiFi.
    - Fixed some links.

  - Examples:

    - The NitroFS Maxmod example has been improved. It now shows how to play
      sound effects, and it shows how to load modules and samples using the
      definitions header and the soundbank names dictionary.
    - All Maxmod examples now do proper error checks, and they free the
      resources used by Maxmod when exiting the example so that users that copy
      the examples can see how to do it properly from the start.
    - Fix warnings related to `printf()` in Maxmod examples.

### Version 1.24.0 (2026-09-21)

- libnds:

  - Fix date/time conversion from FatFs to libc `stat()` struct fields. The date
    and time values were switched in the conversion helper.
  - Remove an incorrect check in `truncate()`, which prevented it from working
    at all.
  - Fix SD card initialization in melonDS. Move code that enables SCFG bits
    related to the SD/NAND to the `TMIO_Init()` function. This fixes a bug
    discovered by @edo9300, which will eventually be fixed in melonDS, but we
    need a fix in libnds for versions of melonDS without the fix.
  - Add workarounds to avoid filesystem-related issues in no$gba. no$gba doesn't
    support single-block SD read commands, only multi-block read commands, so
    they are now disabled when no$gba is detected. Also, no$gba provides a valid
    device list, but it points to a location in NAND, which is a problem because
    NAND doesn't work with the driver in libnds. Device list parsing has been
    disabled in no$gba.
  - Refactor code that prints assertions so that it doesn't use `printf()`,
    which uses TLS (thread-local storage). ARM7 assertions are printed from an
    ARM9 IRQ handler, with no access to TLS, so we need at least a way to print
    the ARM7 assertions without using `printf()`. This change fixes an infinite
    crash loop that would be caused when the ARM9 tries to print an ARM7 crash
    message, but the ARM9 crashes itself when trying to access TLS.
  - Add 64 by 64 divide helper (`divmod64_asynch()`, `divmod64_result()`,
    `div64_64()`). @Kuratius
  - Optimize quadrant correction in `atan2_f32()`. @Kuratius
  - Initialize some local variables to 0 to prevent bugs.

- Maxmod:

  - Update documentation related to mmutil.

- mmutil:

  - Improve code that resamples instruments. @Aikku93
  - Clean and document instrument flags `%o` and `%c`. They must be in the
    instrument name, and they only affect NDS hardware sampling mode.
  - Improve code that reads XM pattern data to fix XM files saved with
    NitrousTracker.
  - Delete GBA/NDS demo ROMs before creating a new one.

- SDK:

  - Add initial scripts to test most of the examples and tests automatically.

    - In total, 183 examples and tests are now tested automatically. There are
      47 more that haven't been automated, so about 80% of the them have been
      automated.
    - They depend on [libretro.py](https://github.com/JesseTG/libretro.py) and
      [melonDS DS](https://github.com/JesseTG/melonds-ds). The core runs in
      headless mode, so it can run in any machine and it doesn't have to spend
      any time setting up any emulator graphical interface.
    - BlocksDS now has a python package called `blocksds_testing` with wrappers
      for `libretro.py` so that test runner scripts are shorter. It supports
      pressing keys, using the touch screen, having a DLDI and SD filesystems,
      microphone input and solar sensor input, and it's also possible to select
      between DS and DSi modes. There's also a helper to translate key names to
      screen coordinates for the default keyboard of libnds.
    - Some of the tests currently require BIOS, NAND and firmware dumps. They
      aren't distributed in the BlocksDS repository, but It's very easy to dump
      the files from your own console.
    - Currently there is no way to test audio-related examples, so the examples
      about libnds audio, Maxmod and LibXM7 aren't automated yet.
    - There are two ways to verify that a test has passed:

      - Take screenshots during the test execution and compare them with
        reference screenshots. The screenshot can be restricted to only part of
        the screen.
      - Check the emulator debug logs and look for specific "test passed" or
        "test failed" strings printed by the test code.

    - The test runner script looks for any known build system in each test
      folder. It cleans the test, builds it and then runs it. It supports:

      - `Makefile`: Default build system of BlocksDS.
      - `build.py`: ArchitectDS.
      - `build.sh / clean.sh`: Generic build script that uses other build
        systems internally, but it may also copy files around or do some special
        handling.

  - Examples and tests:

    - Lots of examples and tests have been modified so that they can be tested
      reliably. Now, some of them:

      - Require the user to press a button to animate things displayed on the
        screen so that the animation step doesn't depend on how long the
        application took to start.
      - Print debug messages to the emulator debug console like "test passed",
        which is useful in tests that have different results each run (like the
        DSWiFi examples that download websites, which print the request
        timestamp).
      - Have been fundamentally modified so that the new calculated values are
        useful for an automatic test, like the dynamic library examples, which
        printed the exact address where some functions were loaded.
      - Have reduced waiting times.
      - The random seed is fixed so that the tests are reproducible.

    - The `default_keyboard` example now lets the user select the keyboard
      modifiers mode (it can be set to regular or sticky mode).
    - A new test that converts 4 BPP graphics with grit has been introduced.
      This is discouraged (ptexconv is better at generating palettes) but it's a
      good idea to have it as a regression test.
    - Fix the 256 color screen in the custom console example. The first 8 colors
      were displayed as bright colors instead of their regular intensity.
    - Fix canvas limits in gesture recognition example. The buffer was flipped
      and it wasn't possible to draw in points with x greater than 192.
    - The `hw_sqrtf()` test has been moved to the math tests folder.
    - The `utime` test doesn't crash anymore when `argv` isn't provided.
    - Add test to verify the locations and sizes of DTCM and ITCM.
    - Allow the `all_filesystems` example to work without NAND so that it can
      run on no$gba.

  - Documentation:

    - A new contribution guide has been added.
    - Fix links to The Mod Archive (reported by @Wolfvak and @asie) and Megan
      Gozzard's websites from the documentation.
    - The tutorial now has a warning telling users to avoid writing to NAND in
      their applications.
    - The release process page has been updated to mention the new automated
      test scripts.
    - The "getting support" page has been updated.

  - Makefile error checks now print the reference version instead of just
    saying that the check has failed. Reported by @edo9300

### Version 1.23.0 (2026-08-24)

- libnds:

  - Fix SCFG checks in SD/MMC initialization code. They prevented it to work
    when the NDS ROMs were loaded from entrypoints with locked SCFG registers.
  - Fix legacy console color commands (SGR commands).
  - Fix `ftruncate()` and `truncate()`. Reported by @edo9300.
  - Add an optimized fixed point `atan2()` to libnds as `atan2_f32()`. @Kuratius
  - Implement `atanLerp()`. It had been in libnds as unfinished commented code
    for a long time.
  - Comment-out some I2C functions that aren't implemented.
  - Fix some comments.

- grit:

  - Improve support of external palettes and tilesets:

    - Option `-fx` has been fixed. It loads a tileset from an image (for
      example, in PNG format) and its palette. Then, it converts all the
      provided images using that tileset. Note that `-pS` and `-gS` need to be
      used to export the shared palette and tileset. If the images use tiles
      that aren't in the reference tileset, the conversion will fail.
    - Option `-fw` has been implemented. It loads a palette from an image and it
      uses it as palette to convert all the provided images. Note that `-pS`
      needs to be used to export the shared palette. If the images use colors
      that aren't in the reference palette, the conversion will fail.
    - Currently, `-fw` and `-fx` can't be used at the same time.
    - `-gT` and `-pT` aren't supported when an external palette is provided, the
      transparent color is color index 0. However, they are supported when an
      external tileset is provided.

  - Make the palette merging code ignore the palette alpha channel, which is
    meaningless, to merge palettes correctly.
  - When converting to paletted formats from true color formats, grit used to
    compare 8 bits per RGB channel when looking for a color in a palette.
    However, the GBA and NDS only support 5 bits per channel, so grit now
    ignores the bottom 3 bits when doing comparisons. However, it prints warning
    log messages whenever a comparison isn't exact.
  - Initialize palette correctly when loading images with libplum.
  - Some minor code cleanups and additional log messages.

- SDK:

  - Fix some typos in the documentation.

  - Tutorial:

    - Mention how to convert images to use multiple extended palettes in one
      image.
    - Mention the problems when converting 4 bpp backgrounds with grit, how to
      convert them with SuperFamiconv, and how to use the result with some
      examples.
    - There's a new section that compares grit with ptexconv and SuperFamiconv.

  - Examples:

    - The `bg_regular_4bit` and `bg_grf_types` have been refactored to use
      ptexconv instead of grit to convert 4 bpp backgrounds. ptexconv supports
      easy conversions from aribtrary images to images with 16 palettes of 16
      colors, grit makes it more difficult. `bg_regular_4bit_shared_pal_tileset`
      has been refactored to use SuperFamiconv, which also converts to 4 bpp
      correctly, and has good support for shared palettes and tile sets.
    - Add example of how to convert an image to use multiple extended palettes
      with ptexconv.
    - Fix transparent color in grit files in some examples. They were using
      `FFOOFF` instead of `FF00FF`.
    - New example of how to convert images using an external reference palette,
      and another one that shows how to convert it with an external reference
      tileset.
    - Make the metamap example use 8 bpp instead of 4 bpp. 8 bpp is easier to
      use from grit.
    - Print some missing controls in some examples.

  - Tests:

    - New test for `atan2_f32()`. @Kuratius
    - New test for the trigonometric functions of libnds.

### Version 1.22.3 (2026-08-08)

- libnds:

  - In previous versions, `__aeabi_read_tp()` showed an error message when it
    was used while the CPU is in IRQ mode, but only in debug builds. This could
    have caused hard-to-detect bugs in projects that never do a debug build, so
    the error message is now active always.
  - The default debug exception handler used `printf()`, which caused an
    infinite exception loop in debug builds when an exception happened in IRQ
    mode in debug builds. Now the handler uses custom print routines that don't
    require thread-local storage (TLS).

- DSWiFi:

  - Add notes to the documentation to mention that `printf()` can't be used from
    packet handlers, as well as any function that requires TLS.
  - Stop multiplayer CMD frames from sharing the TX buffer with non-CMD frames.
    The CMD machinery retries autonomously from interrupt context: on a
    failed exchange, `Wifi_Intr_MultiplayCmdDone` re-runs the CMD builder. If
    there was another non-CMD frame in the queue, it would already have been
    copied to the TX buffer, and it would be corrupted. @silverdempa
  - Remove reference to outdated `ASSOCSTATUS_CONNECTED` in the documentation.

- grit:

   - When generating a merged palette, exit with an error message if the palette
     is too big instead of simply showing a warning that can be easily missed.
   - Fix and document behaviour of `-fx`. Previously, it took the path of an
     image that contained a tile set. Then, it used it as base to generate a new
     tile set from the original file and the other input files passed to grit.
     Finally, it saved the resulting tileset to the same file.

     - The save step is buggy, and the only tiles that are saved correctly are
       the ones of the first input image. This remains broken, and it prints an
       error message if it is attempted.

     - The behaviour itself doesn't make a lot of sense. Normally you want to
       take a tileset as input or as output, but the build process shouldn't
       overwrite a file that has been used as input.

       The new behaviour is that "-fx" tries to load a file. If the file exists,
       it will use it as base tileset for the conversion process as before. If
       the file doesn't exist, it will be created at the end of the conversion
       process. However, this is still broken.

   - Add status log messages that print the number of tiles processed.
   - Fix a log message to show the right WARNING prefix.
   - Remove some outdated comments that talked about freeimage.

- SDK:

  - The Wonderful Toolchain's ARM toolchain component has been updated to
    binutils 2.47, GCC 16.2.0, and picolibc 1.8.12. @asie
  - Handle symbols with empty or `.LC`-prefixed names in `dsltool`.
    @trustytrojan
  - Add new section to the tutorial about how to convert with shared graphics.
  - Fix some Doxygen warnings.
  - Update updating guide with mention about the `__aeabi_read_tp()` issue.

  - Examples:

    - Add examples of how to convert graphics sharing palette or tile sets with
      grit and ArchitectDS. The following examples have been added:

      - 4 bpp tiled background, shared palette.
      - 4 bpp tiled background, shared palette, shared tile set.
      - 8 bpp tiled background, shared palette.
      - 8 bpp tiled background, shared palette, shared tile set.
      - 8 bpp tiled background, shared palette, shared tile set, in GRF files.
      - 8 bpp bitmap background, shared palette.

    - Improve `get_website` DSWiFi example. The connection to the server is now
      closed correctly. Also, now it downloads two websites instead of one.
    - Fix `multiplayer_packets` example. It used to use `printf()` in the packet
      handlers, which isn't allowed because it requires thread-local
      storage (TLS). This only caused an error message in debug builds, release
      builds didn't detect the problem.

  - Tests:

    - Add a stability test of local communications using DSWiFi.

### Version 1.22.2 (2026-07-25)

- libnds:

  - Check `SCFG_EXT` when initializing SDMMC devices. This reports a useful
    error message when the entrypoint used to run DS ROMs in DSi mode doesn't
    have permission to use the devices. Reported by @edo9300.
  - Update link to GRF format documentation.
  - Remove `fcntl.h` header from libnds to avoid mismatches in defines between
    the ones used by picolibc and libnds. DSWiFi still works because lwIP
    doesn't redefine values already defined in `lwipopts.h`, and that header
    includes `fcntl.h`. Reported by @Gapagapi1.
  - Fix a buffer overflow in the `nocashWrite()` and `nocashMessage()` ASM
    functions that caused a crash if a message was at least 120 characters long.
  - Refactor `nocashWrite()` and `nocashMessage()`. The ARM9 functions
    are now in C, and they use a different system to send messages to the
    emulator, which is more efficient. The ARM7 functions have been kept
    unchanged because melonDS doesn't support the new system in the ARM7, only
    in the ARM9.

- grit:

  - Fix `cldib_save()`. This function didn't autodetect the image format to
    use, so libplum failed to save the image. Now, it detects PNG, GIF and BMP
    extensions and uses the right format to save images. However, this only
    affects the `-fx` option, which is still broken: it only exports correctly
    the tiles used by the first image passed on the command line, the other
    tiles are exported as black tiles. Note that the shared tiles exported as
    binary data are correct, this only affects the PNG/GIF/BMP file that can
    optionally be exported with `-fx`.
  - Fail when sharing graphics between images that have different formats
    internally in grit. This shouldn't be possible when using grit normally.
  - Some internal changes so that `dib2plum()` creates a copy of the original
    image so that the original isn't modified when changing the format of the
    image before passing it to libplum.
  - Use `lprintf()` instead of `fprintf()` for consistency.

- SDK:

  - Remove `-thumb-interwork` from all makefiles that still had it. Reported by
    @asie.
  - In some audio examples, call `enabledSound()` before initializing other
    audio libraries. This isn't strictly required, but it makes more logical
    sense.
  - Add an example of reading files with POSIX functions like `read()`.

### Version 1.22.1 (2026-07-19)

- libnds:

  - Don't load graphics in `consoleSetFont()` if they don't exist.
  - The escape sequence handler hook function prototype has changed to also
    receive a pointer to the current console. This is a compatibility break, but
    the hook was added in version 1.22.0, so it has very low impact.
  - Use non-bright colors by default in the console in enhanced SGR mode. This
    is a compatibility break, but the enhanced SGR mode was also added in
    version 1.22.0, so it has low impact.
  - `keyboardFifoGetc()` and `keyboardFifoStoredCharacters()` are now public,
    they may be useful for people using custom keyboards and not using OS
    functions like `read()`.
  - Update keyboard internally in blocking `stdin` reads. Instead of expecting
    the user to create a thread that updates the keyboard, do it here. It can
    become very awkward to have a thread that calls `scanKeys()` that isn't the
    main thread. This reverts the change in version 1.22.0 that required a
    second thread to update the keyboard.

- DSWiFi:

  - Use SHA1 implementation from DSi BIOS instead of Mbed TLS to reduce the size
    of the binary by 4 kiB. @asie
  - Remove a redundant definition of `fcntl()`.
  - Replace the only `printf()` in the code by a `libndsCrash()`.

- SDK:

  - Use integer printf in default ARM7 core to save 6 kiB from the final binary.
    @asie
  - ncurses has been ported to BlocksDS. It has been added to the documentation
    page of third-party ported libraries.
  - The tutorial now mentions the console and keyboard improvements of version
    1.22.0 and 1.22.1.
  - There's a new example that shows how to use ncurses in BlocksDS.
  - The custom console example has been updated to use the new hook function
    prototype and to use bright colors explicitly.
  - The debugging guide now has a screenshot of how the assert handler looks
    like.
  - The ARM9+Teak default makefiles now use the ARM7 core without DSWiFi by
    default to match the behaviour of other Makefiles. This is a compatibility
    break.
  - Update examples that do blocking reads from `stdin` to not create a thread
    to update the keyboard.

### Version 1.22.0 (2026-07-15)

- libnds:

  - FatFs has been updated to R0.16p2. @asie
  - Fix mutex handling in FatFs system callbacks. The function was attempting to
    acquire the lock only once instead of waiting for a while before giving up.
    The new code waits until the lock is acquired. The bug caused disk read
    errors when using filesystem functions from more than one thread.
  - The ARM9 console code has received lots of internal changes:

    - Two superfluous fflush() calls have been removed. `stdout` and `stderr`
      aren't buffered, so they aren't needed. Also, this fixes a crash when
      `consoleSelect()` is called from interrupt handlers (like when the
      ARM7 calls consoleFlush()).
    - The old handler of ANSI CSI escape sequences (Control Sequence Introducer)
      was incorrect. However, the incorrect behaviour has been there for 18
      years. [This patch](https://codeberg.org/blocksds/libnds/commit/a35c0d8aca35d8198d2bc71411b69f2722efb133)
      added a half-correct handler (it only supported handling one command
      instead of multiple commands, while
      [this patch](https://codeberg.org/blocksds/libnds/commit/5e1b1091af6fd435d8f3ad948d8ee1db79a2830f)
      introduced the buggy behaviour (it forced the commands to be in a specific
      order, and the intensity command doesn't behave like it should). However,
      all DS applications that use color in the console depend on the buggy
      behaviour, so it has been kept as the default behaviour.
    - `consoleEnhancedColorHandler()` has been introduced. It switches the CSI
      handler to support an arbitrary list of commands (up to a maximum of
      `LIBNDS_CONSOLE_MAX_ANSI_PARAMS`). This handler also supports 256-color
      and direct 24-bit color modes. The information is saved in new fields
      added to the `PrintConsole` struct. However, the default console of libnds
      doesn't support more than 16 colors, so the other modes only work in
      custom consoles.
    - Longer ANSI escape sequences can be used. This is important when using
      direct 24-bit color mode, as it uses fairly long escape sequences.
    - The type used to store CSI commands has been changed from `int` to
      `uint8_t` to save space in the stack.
    - Two new hooks have been added to the `PrintConsole` struct. The user can
      use `HandleSgrCodes` to handle all SGR commands with custom code and
      completely replace the code of libnds. `HandleEscapeSequence` is called
      whenever an unknown escape sequence is found.
    - The `PrintConsole` struct now has a `userData` pointer that can be used by
      the user to point to any custom data used by custom consoles. This pointer
      is always ignored by libnds.
    - `consoleSetBackgroundColor()` has been added, which can be used to set the
      background color without using ANSI escape sequences.
    - Sequences `ESC [ n A`, `ESC [ n B`, `ESC [ n C` and `ESC [ n D` have been
      fixed. They now move the cursor at least one character (0 is treated as 1)
      and a missing number moves the cursor one character, as expected.
    - Allow debug console init before regular console init. Calling
      `consoleInit()` or similar after calling `consoleDebugInit()`,
      `consoleSetCustomStdout()` or `consoleSetCustomStderr()` no longer
      overwrites the handlers.
    - It is now possible to use a custom `putc` handler even if no font has been
      defined. This can be useful for custom consoles that rely on custom
      drawing code.
    - The console buffer is no longer cleared on init unless it is also loading
      font graphics. We shouldn't assume that we know how to clear the console
      if we aren't loading graphics with a known format.
    - The type of the background ID has been changed from `int` to `s8` to save
      some space.

  - Some `termios` placeholder functions have been implemented.
  - A new 64-bit system tick counter has been implemented. It relies on a
    hardware timer, which has been setup with a divider of 64, which gives it a
    resolution of approximately 1.9 microseconds. Currently, it needs to be
    enabled with `systemCounterSetup()`. Note that it isn't advisable to use it
    for now, it should be considered to be prototype code.
  - `sleep()` and `usleep()` have been implemented. They use the tick counter
    internally.
  - `stdout` and `stderr` have been turned into buffered file streams. This is
    an internal change that shouldn't affect any user, but it makes picolibc
    treat them differently, and it fixes `fileno(stdout)` and `fileno(stderr)`.
  - `stdin` has also been modified:

    - libnds now implements a FIFO buffer that holds characters read from the
      libnds keyboard. It's also possible to push characters manually to the
      buffer if the keyboard of libnds isn't used. When using a custom
      keyboard, `keyboardFifoStart()` needs to be called first, and
      `keyboardFifoPutc()` can be used to add characters to the FIFO, while
      `keyboardFifoUnputc()` can be used to delete the last character.
    - `fileno(stdin)` now works.
    - Added support for ioctl(). Only `FIONBIO` and `FIONREAD` are supported.
    - Added support for fcntl(). Only flag `O_NONBLOCK` is supported.
    - Added support for non-blocking keyboard input while using system calls
      like `write(STDIN_FILENO, buffer, size)`. This requires the user to
      call `keyboardFifoUpdate()` regularly. It can be done in the main
      application loop or in a second thread.

  - The keyboard of libnds has also received some improvements:

    - Normally, every key pressed in the keyboard corresponds to an integer
      value, which is pushed to the `stdin` FIFO buffer as a `char`. The new
      hook `OnKeyPutc` is called whenever a key is pressed. It allows the
      developer to detect specific key pressed and push multiple characters to
      the `stdin` buffer. This can be useful if the keyboard needs to generate
      ANSI sequences (which isn't normally required by applications).
    - The code has been refactored to not rely on `keysDown()` or `keysUp()`, so
      `keyboardUpdate()` will work even if it's called at a different rate than
      `scanKeys()`.
    - When `read(STDIN_FILENO ...)` is used to do a blocking read, it no longer
      updates the keyboard automatically. Instead, the developer must have a
      different thread that updates the keyboard and calls `keyboardFifoPutc()`
      to add characters to the `stdin` FIFO. Also, the function no longer blocks
      or starts the keyboard if the FIFO has enough characters to fulfill the
      requested read. Instead, it only blocks if more characters have been
      requested than the ones that are available.
    - The old behaviour of the CTRL and ALT keys isn't very useful. They simply
      detect a key press and pass it to the FIFO buffer. However, it isn't
      possible to press two keys at once with the touch screen, so two new modes
      have been added to the keyboard. One of them keeps CTRL/ALT held until any
      other key is pressed. The other one keeps them pressed until they are
      pressed again. Variables `ctrlPressed` and `altPressed` can be read to
      detect their current state.
    - In `getc()`, don't call `keyboardShow()` if the keyboard is already
      visible.
    - Add `keyboardIsVisible()` to check if the keyboard is visible or not.
    - Some minor cleanup, like using escape characters (like `\b`) instead of
      integer values in enum values.

  - `ioctl()` and `fcntl()` are now supported for any file descriptor, not just
    DSWiFi socket descriptors. They have been added to the `device_io_t` struct
    so that custom devices can also add support for them.
  - The headers `fcntl.h` and `sys/ioctl.h` have been added to libnds (with a
    basic set of defines, enough to build some projects like Bunjalloo) so that
    they are used as reference between all libraries.
  - Support `R_ARM_V4BX` static relocation type at runtime in DSL files.
    @trustytrojan
  - Header `sys/statvfs.h` has been removed from libnds as picolibc comes with
    its own version of the header now. @asie

- DSWiFi:

  - Use the new `ioctl()` and `fcntl()` hooks of libnds. Some definitions and
    headers are now in libnds so the corresponding headers have been removed.
  - Arm the TSF compare when the firmware leaves it unprogrammed. A DSi booting
    an NDS flashcart in DS-compat mode sometimes inherits garbage, and host mode
    silently airs no beacons at all - the API reports success, the state machine
    reaches AP mode, but no console can ever find the room. @tymalo

- Maxmod:

  - Add details to the documentation about how to setup OpenMPT to sound more
    like Maxmod would.
  - Small change to support bigger BPM values in the future.

- mmutil:

  - Fail with a proper error message when some XM songs have values in the
    header that don't fit in 8-bit integers. This needs to be fixed in the
    future.

- SDK:

  - picolibc has been updated. `fopencookie()` is now supported. @asie
  - Updated the updating guide.
  - Fix the VRAM and IWRAM ARM7 linkerscripts. @lifehackerhansol

  - Tutorial:

    - Mention that most I/O registers are per-CPU, not shared between CPUs.
    - Improve alpha blending section to show how to use transparency with bitmap
      sprites without using EVA/EVB/EVY.
    - Mention how to make OpenMPT sound more like Maxmod would sound.
    - Update keyboard tutorial to mention how to do blocking and non-blocking
      reads from `stdin` with `read()`, `fread()` and `scanf()`.

  - Examples:

    - Add an example of how to implement a custom console with the libnds API.
      The console uses a bitmap background instead of tiled background, and it
      shows how to use 256-color and direct 24-bit color modes. It also supports
      multiple font sizes, which can be changed at runtime.
    - Improve alpha blending example to show how to use transparency with bitmap
      sprites without using EVA/EVB/EVY.
    - Update ANSI console example to use compliant escape sequences.
    - Add examples to show how to use `fread(stdin)`, `read(STDIN_FILENO)` and
      `scanf()` in non-blocking and blocking modes.
    - Update the device I/O example to show the new `ioctl` and `fcntl` hooks.
    - Update certificate of `example.com` used in the Mbed TLS example.

### Version 1.21.1 (2026-06-16)

- SDK:

  - Fix Docker image build.

### Version 1.21.0 (2026-06-16)

- libnds:

  - Small FatFs update.

- Maxmod

  - Add missing target `ds` to list of phony targets.

- DSWiFi:

  - Small refactor of internal code to allow users from loading custom code in
    the Xtensa CPU of the WiFi board in DSi consoles. This code is still a
    prototype and it may change. @PoroCYon

- libath6k:

  - This is a new library designed to contain helpers to develop code for the
    Xtensa CPU of the WiFi boards of DSi consoles. For now it's a placeholder
    with some register definitions.

- SDK:

  - Initial prototype macOS support. @asie
  - Small update to dldipatch to build in macOS. @asie
  - binutils has been updated to 2.46.1 in Wonferful Toolchain. @asie
  - The default makefiles now allow the developer to override the specs file.
    @edo9300
  - The alternative ARM7 linkerscripts (VRAM/IWRAM) have been updated to build
    again.  They haven't been tested, so they may still be broken.
  - libath6k has been added as a new submodule.
  - There is a new makefile to build Xtensa binaries.
  - A new example has been added showing how to build and load an Xtensa binary.
    This is based on [Emulator Examination](https://www.pouet.net/prod.php?which=105928)
    by PoroCYon.
  - Reduce the size of the Docker images by cleaning the Wonderful package
    cache. This should save ~130-140MB on the slim image, and even more on the
    full image. @asie
  - Improvements in the microphone example: the waveform can now be drawn with
    linear interpolation and it can be paused. @abdelali221
  - The ITCM/DTCM test has been updated to use the new macros.
  - Support `R_ARM_V4BX` relocation type in `dsltool` and fix a memory error.
    @trustytrojan

  - Documentation:

    - Add setup guide for macOS.
    - Mention the supported CPU architectures for the supported OSes.
    - Mention the existence of the tutorial in the FAQ.
    - Hextra has been updated to version 0.12.2+git. @asie
    - The updating guide now mentions the new macros to move code/data to
      ITCM/DTCM/TWL sections. @asie
    - A new section has been added to explain the differences in loading data
      and saving data in official games and homebrew applications.
    - The setup instructions have been updated to mention the Xtensa toolchain
      of Wonderful Toolchain. Also, the instructions to install the Teak and
      Xtensa toolchains have been clarified.

  - Tutorial:

    - The documentation about how to use the makefiles of BlocksDS has been
      moved to the tutorial and improved.
    - The tutorial now mentions how to link additional libraries provided by
      BlocksDS.
    - Improvements in the explanation of what each prebuilt ARM7 core does.
    - Added an explanation about how cache affects shared memory between CPUs.
    - Added a warning about how writing to Slot-2 RAM can only be done in 16 and
      32-bit units.
    - The tutorial now warns against using `scanKeys()` outside of the
      application main logic loop.
    - The examples that use macros to move code/data to `twl` sections have been
      updated.
    - Small logic fix in device I/O sample code.
    - Small fix in input sample code. @nithitsuki
    - Minor rewording of some paragraphs and fixed links.

### Version 1.20.0 (2026-04-26)

- libnds:

  - Improve support of `DISPCNT` tileset/tilemap base steps in the background
    functions. Functions like `bgGetMapPtr()` will now check the current setting
    when calculating addresses instead of assuming that the steps are zero.
  - Fix handling of files when `O_CREAT` is used in `open()` in FAT filesystems.
    Thanks to @lifehackerhansol for the proposed fix.
  - Use the right console when the pointer is not `NULL`. Functions
    `consoleSetCursor()`, `consoleAddToCursor()`, `consoleGetCursor()` and
    `consoleSetColor()` always operated on the current console, even if a
    different console had been provided as a pointer.
  - Timers are now stopped before being set up in `timerStart()`.
  - Improve the default exception handler by using MPU information to determine
    code/data regions instead of checking hardcoded regions.
  - Fix `oamSet()` not setting `isHidden` flag and skipping initialization
    altogether. @BlueTheDuck.
  - Add functions `CP15_GetRegion()` and `CP15_SetRegion()` to manipulate MPU
    regions easier. Previously, it was needed to use functions like
    `CP15_GetRegion0()` or `CP15_SetRegion2()`, which forced the user to encode
    the region number in the function name. The new functions are more flexible
    as they take the region number as an argument.
  - Wait for LCD initialization bit in `initSystem()` when the code is running
    on a DSi.
  - Add placeholders for `wait()` and `waitpid()` to improve compatibility with
    cross-platform code.
  - The `elapsed[]` array used by the timer functions is now private.
  - Fix build warnings in ARM7 code that uses the TCM macros found in
    `ndstypes.h`. Now they are defined as empty in ARM7 code.
  - Move implementation of some background-related functions out of the header.
    The functions are likely to be used in several parts of a regular
    application, so it's better to not have them as `static inline`, which would
    cause multiple copies to appear in the binary.
  - Use file descriptors (`int`) instead of `FILE` pointers when opening the NDS
    ROM to be used for NitroFS. THis saves a few KBs in the final ROM in the
    unusual case of an application that doesn't use any of the functions that
    use `FILE`.
  - Improve internal libnds names of MPU region names for clarity.
  - Add some CP15 defines to access TCM information without using magic numbers.
  - Remove calls to `setvbuf()` with no effect in the ARM9 console code.
  - Use `NDEBUG` instead of nonexistent `DEBUG` in `dlmalloc` setting
    configuration.

- Maxmod:

  - Fix `mmEffectVolume()` in the DS mixer.
  - Add more information to the song error callback `MMCB_SONGERROR`.
  - Add define `MM_SFXHAND_INVALID`, which represents and invalid `mm_sfxhand`.

- mmutil:

  - Add a new NDS demo ROM to the repository. The code of the old demo had been
    lost, and the demo wasn't too flexible so it needed to be improved anyway.
  - Refactor code that generates a self-contained NDS demo ROM with `-b -d`.
    Instead of including the soundbank as data in the ROM, it is now included as
    part of its NitroFS filesystem, which allows it to be as big as needed.
    Also, the new code uses `ndstool` to build the ROM instead of having custom
    code to generate a NDS header. The old strategy couldn't work in DSi mode,
    so it would have been impossible to support loading the demo from the SD
    slot of the DSi. Thew new system allows the ROM to work from anywhere.
  - Add a new GBA demo ROM to the repository. The source code of the old demo
    was in assembly, so it needed to be rewritten anyway. Also, the old demo was
    less flexible than the new one.

- SDK:

  - Reduced size of Docker images. @pgattic
  - Allow selecting individual source code files in the default Makefiles.
    Previously it was only possible to select folders by setting `SOURCES_S`,
    `SOURCES_C` and `SOURCES_CPP`, and the Makefile would search for all source
    code files in that folder and its subfolders.
  - Add support for generating `compile_commands.json` files to the default
    makefiles. It can be enabled by setting the `COMPDB` variable to 1.
  - Some defines have been re-added to the default Makefiles. They were in the
    `specs` files, but it's needed to add them to the Makefile so that the
    `compile_commands.json` files have all the relevant defines.
  - Add some sample VSCode/VSCodium configuration files and a section to the
    tutorial about how to use them.
  - Remove link from documentation to avoid readers from potentially clicking on
    it. @19tracks

  - Tutorial:

    - Improve the "first program" chapter with information of how to get started
      with a template/example and how to use the user settings in the default
      Makefiles.
    - Mention incompatible audio file formats in the audio chapter.
    - Mention the global tileset/tilemap step in the backgrounds chapter.

  - Examples:

    - Add an example of using DISPCNT tileset and tilemap steps.
    - Update key state in wait loop in the Maxmod NitroFS example so that it
      actually ends when the user presses a key.

  - Tests:

    - Add test to verify some parts of the default exception handler.
    - Simplify the test that checks MPU regions.

### Version 1.19.1 (2026-03-23)

- libnds:

  - Make `<sys/dirent.h>` more compatible with picolibc to fix C++ filesystem
    code. @asiekierka
  - Add a symbol resolver callback for libraries that may depend on symbols
    present in custom locations (or in other dynamic libraries). @trustytrojan

- grit:

  - Fix remaining C++ warnings. Add lots of error checks to the code that reads
    and writes from the filesystem.

- SDK:

  - Add an example that uses C++ to iterate through directories and read files.
  - Add new chapter to the tutorial to explain how to use the device I/O
    interface.
  - Mention the device I/O interface in the migration guide from devkitARM.
  - Improve the littlefs example.
  - Stop enforcing C and C++ standard versions when building the tools. Instead,
    let the compiler pick the default one.

### Version 1.19.0 (2026-03-16)

- libnds:

  - Added a system to attach custom filesystems to libnds. The developer of the
    application needs to define a `device_io_t` struct with callbacks that do
    the filesystem-specific work. Then, the developer has to call
    `deviceIoAdd()` to make libnds start using the fileystem. This interface has
    been designed in a way that doesn't pull in all the filesystem-related code
    of the FAT and NitroFS implementations, only the functions that are actually
    used. For user-provided filesystems, all functions are always included in
    the final binary.
  - Properly address main binary globals when loading DSLs. `R_ARM_ABS32` and
    `R_ARM_TARGET1` didn't work properly. @trustytrojan
  - Implement veneer generation for `R_ARM_JUMP24` jump to Thumb. Previously,
    `dlopen()` would just fail on this kind of relocations. @trustytrojan
  - Avoid pulling in libc keyboard code if keyboard not used by program. Saves
    around 2 KiB of RAM in those cases. @asie
  - Add new macros to add functions and variables to ITCM and DTCM. The new
    macros add all the symbols to their own individual sections so that the
    linker can use `--gc-sections` properly. The old macros have been updated as
    well, but they work worse than the new macros. @PoroCYon
  - Modularize all dirent filesystem functions (`opendir()`, `closedir()`...)
    and functions like `access()`, `chdir()` and `getcwd()`.
  - Reorganize code related to filesystem system calls and rename some files.
  - Optimize `fat_utime()` to call `fat_utimes()` directly instead of
    `utimes()`. @asie
  - Surround attribute names with double-underscores to prevent collisions with
    macro names. @PoroCYon

- Maxmod:

  - Add functions to get the currently active handlers. @copyrat90
  - Add a per-tick callback event. @copyrat90

- DSWiFi:

  - TWL: Implement timeouts for SDIO transfer functions: melonDS doesn't
    implement CMD3, CMD5 or CMD7 in SDIO mode. @PoroCYon
  - TWL: Fix length alignment calculation in BMI read/write payloads. @PoroCYon
  - TWL: Make BMI commands only write to mbox[0xff] for very last byte: Writing
    all BMI command data to `MBOX[0xff]` greatly confuses melonDS. @PoroCYon
  - TWL: Drain entire packet buffer: melonDS sends `READY_EVENT` and
    `REG_DOMAIN_EVENT` at the same time, DSWiFi only sees one IRQ. @PoroCYon
  - TWL: Fallback to CMD52 if CMD53 fails. @PoroCYon

- SDK:

  - Add an example of how to use the new device I/O interface to add a new
    device that uses [littlefs](https://github.com/littlefs-project/littlefs).
  - Improve the basic dynamic library demo so that the dynamic library uses a
    regular variable from the main binary. Previously it only used a variable
    from a TLS section.
  - Fix the DTCM/ITCM regions test. The DTCM memory addresses hadn't been
    updated.
  - Add an option to ignore unresolved symbols in dsltool. @trustytrojan
  - Add support to the CMake build system for DSL files. Function
    `blocksds_create_dsl` has been added. @trustytrojan
  - Fix all remaining compiler warnings in ndstool.
  - Update notes about the default ARM7 core in the documentation.

### Version 1.18.1 (2026-03-07)

- libnds:

  - Replace some instances of `__attribute__()` by defines. The defines are
    empty when IntelliSense reads the headers, which allows it to run without
    errors.
  - Refactor a lot of the filesystem-related code to make it more modular.
  - Check if some functions (`unlink()`, `rmdir()`, `mkdir()`, `rename()`) are
    called with a NitroFS path and fail in that case.
  - Some updates for picolibc 1.8.12. @asie
  - Add placeholders for `clock_gettime()` and `clock_settime()`. They simply
    return an error, but that's enough for MbedTLS and libcurl to work.
  - Remove `machine/_types.h`, which is now in picolibc.

- DSWiFi:

  - Allow inlining `htons()` and `htonl()`. Reorganize some headers. @asie
  - Create `sys/ioctl.h` header so that it gets included before the one of
    picolibc to prevent function definition conflicts. This header is included
    from `sys/socket.h` for backwards-compatibility.

- Maxmod:

  - Add `mmStreamVolume()`. @dvdo

- grit:

  - Update documentation (introduction and GRF format sections).

- SDK:

  - The old makefiles prepend the `ASFLAGS`, `CFLAGS` and `CXXFLAGS` provided by
    the user to the default flags. This meant that the default flags would
    always override the user-provided flags. Now the user-defined flags are
    appended to the default flags so that they can override the defaults.

### Version 1.18.0 (2026-02-22)

- libnds:

  - `glTexImageNtr2D()` introduced. This is an improved version of
    `glTexImage2D()` with fewer arguments and better support for textures in
    `GL_COMPRESSED` format. There is no plan to deprecate or remove the old
    function.
  - `glColorTableNtr()`, `glColorSubTableNtr()` and `glGetColorTableEXT()` have
    been added. They work like `glColorTableEXT()`, `glColorSubTableEXT()` and
    `glGetColorTableNtr()`, but with fewer unused arguments. There is no plan to
    deprecate or remove the old functions.
  - `bgInitHidden()` and `bgInitHiddenSub()` have been implemented. They are
    like `bgInit()` and `bgInitSub()`, but they keep the layer hidden so that it
    can be setup without graphical artifacts on the screen.
  - The new simplified videoGL functions are used in the GL2D library code.
  - The GRF format definitions have been updated. Now there's support for flag
    `GRF_FLAG_COLOR0_TRANSPARENT`, which specifies if a texture has to be loaded
    with color 0 transparent or not. Also, there are new definitions related to
    2D background formats. The previous definitions weren't enough to define all
    possible configurations.
  - DMA channels are now stopped safely during the system initialization.
  - New NDMA and DMA register definitions have been added to be consistent with
    the rest of the register definitions. For example, `REG_DMA0_SRC` is now
    preferred instead of `DMA0_SRC`. There is no plan to remove the old
    definitions.
  - The definitions related to `REG_DISPCNT` have been reorganized and improved.
    Defines `MODE_VRAM_A/B/C/D` have been added because `MODE_FB0/1/2/3` weren't
    very clear.
  - Improved the checks of `bgInit()` and `bgInitSub()` that validate the input
    values in debug builds of libnds.
  - Fix `grfLoadMemEx()` still expecting the size field in GRF chunks. @dvdo
  - Mark some fields in background structs as `volatile`.
  - Improve documentation of `bgInit()`, `bgInitSub()`, `DISPLAY_CHAR_BASE()`
    and `DISPLAY_SCREEN_BASE()`.
  - Fixed the diagram of the background video modes to show video mode 6 layers
    correctly.
  - Fix out-of-bounds reads when handling escape sequences in the console code.
    @trustytrojan:

- DSWiFi:

  - Use new NDMA register definitions.
  - Update the documentation to use functions that support IPv6. The
    introduction of the documentation of Internet mode has been updated to
    mention that DSi mode is supported.

- Maxmod:

  - Use new DMA register definitions.
  - GBA: Rename default mix buffer and mix rate define.

- ndstool:

  - Fix twl region SHA1 hashes in fix header command. @edo9300

- grit:

  - Support GRF flag to define color 0 as transparent in textures.
  - Improve background type definitions in GRF format. Previously it wasn't
    possible to define a map with flat layout but 4 bpp format.

- SDK:

  - Tutorial:

    - Add chapter about the video capture hardware and how to use to display 3D
      graphics in both screens, how to render to texture, etc.
    - Add section about loading backgrounds that use metatiles.
    - Add section about using the 3D clear bitmap.
    - Update the 2D backgrounds section to use `bgInitHidden()` and
      `bgInitHiddenSub()` instead of `bgInit()` and `bgInitSub()`.

  - Examples:

    - The 3D examples now use `glTexImageNtr2D()` instead of `glTexImage2D()`.
      This helps simplify the examples that use `GL_COMPRESSED` textures.
    - The example that loads 3D textures in GFR format has been improved to load
      256-color textures with and withot color 0 transparent.
    - New example of loading backgrounds from GRF files.
    - New example of loading backgrounds that use metatiles converted by grit.
    - New example of using the 3D clear bitmap with depth map.
    - New examples of direct VRAM display and FIFO display modes.
    - Use the `MODE_VRAM_A/B/C/D` defines instead of `MODE_FB0/1/2/3`.
    - Simplify logic that generates ROM names in debug and non-debug builds.
      @steveschnepp
    - In the render-to-texture example, lock the VRAM banks used as video
      capture output to prevent it from accidentally being used as destination
      for new textures. Also, improve the example so that the two modes can be
      selected at runtime instead of only as a build option.
    - Improve the two-pass 3D example to make it stable even during FPS drops.
    - Improve the setup code in the dual 3D example.
    - Update the 2D examples to use `bgInitHidden()` and `bgInitHiddenSub()`.
    - Remove unnecessary LibXM7 ARM7 core from the capture audio example. @asie
    - Improve the blending settings in the motion blur example.

### Version 1.17.1 (2026-01-25)

- libnds:

  - Add a compiler barrier to `glFlush()` to prevent the compiler from
    reordering it.
  - Create libnds-specific defines to hide most instances `__attribute__()`.
  - Fix potential crash when `dlopen()` fails to open the library file (due to
    calling `fclose()` with a `NULL` pointer).

- Maxmod:

  - Document initial mixing mode at boot.
  - Build release and debug versions of the library.

- ndstool:

  - Fix boot of LoadMe DSi hybrid images in no$gba. @asie
  - Disable LoadMe DSi hybrid images by default. They don't boot in DeSmuME.
  - Option `-nl` has been renamed to `-nopass`, and a `-pass` option has been
    added. This is a compatibility break.

- SDK:

  - Fix some linker options in the CMake build system. @asie, @ds-sloth
  - Make the `awesome-blocksds` repository more visible in the documentation.
  - Use `memcpy()` instead of `dmaCopy()` to load graphics data to VRAM in all
    examples and the tutorial. `memcpy()` requires a lot less care than
    `dmaCopy()`, so it's better to use it as an example, and let users switch to
    DMA functions when they understand the issues that can happen when using
    DMA to copy data.
  - Add some warnings to the tutorial about using DMA.
  - Mention the limits of the NitroFS format in the tutorial.
  - Mention the release/debug versions of libraries in the tutorial.
  - The 3D box test example has been improved a bit.

### Version 1.17.0 (2026-01-12)

- libnds:

  - Memory:

    - Move DTCM to `0x2FF4000`, increasing the amount of available memory by
      up to around 16 KiB. This may require slight changes to your code if
      you're writing to or reading from the boot stub area. @asie
    - Pull `dlmalloc` implementation to the libnds repository. This is no longer
      present in picolibc, it has been removed in favour of `nano-malloc`.
      This has a few consequences, which are outlined below. @asie
    - `dlmalloc` has been updated to the latest version. This brings some
      performance improvements on ARM9.
    - The ARM7 environment now provides `nano-malloc` instead of `dlmalloc`. It
      is less performant, though this should not be a problem given the purpose
      specific nature of ARM7 code; however, it saves a few kilobytes of code
      size.
    - In debug builds (`-lnds9d`), heap footers have been enabled in `dlmalloc`,
      enabling early exits when memory corruption is detected during a `free()`
      or `realloc()`.

  - Other:

    - Allow developers to send cothread signals from IRQs safely with
      `cothread_send_signal()`.
    - Fix holding power button for 1 second not turning off the console.
      @RocketRobz
    - Add defines to read the battery status easier: `BATTERY_CHARGER_CONNECTED`,
      `BATTERY_LEVEL_MASK`, `BATTERY_LEVEL_DS_HIGH` and`BATTERY_LEVEL_DS_LOW`.
    - Disable microphone FIFO after stopping microphone capture. @asie
    - Add note to the console documentation that background types with 8-bit map
      entries aren't supported.
    - Add support for programs using the `lstat()` function. @asie
    - Add the `FAT_getShortNameFor()` function to query the FAT short file name
      of a file or directory. @asie
    - Fix value returned by `nandInit()` on failure. @asie
    - `lstat()` has been implemented.
    - Some SPI helpers have been turned into non-inline functions to prevent the
      compiler from including them multiple times in binaries.

- ndstool:

  - Apply LoadMe patch on DSi hybrid images by default - in this case, the data
    is placed at 0xE00, in an area used only for debug arguments.  This fixes
    launching such images on some old carts, including MoonShell <= 2.07. @asie
  - Add explicit option to disable the LoadMe patch, `-nl`. @asie

- grit:

  - Create documentation page based on the contents of the original
    [documentation](https://www.coranac.com/man/grit/html/grit.htm) (only the
    first page has been adapted). All new options added to the BlocksDS port of
    grit have been documented, and the documentation of the options has been
    slightly improved for clarity.

- SDK:

  - The documentation now links to the new page with the documentation of grit.
  - BlocksDS has migrated all repositories to [Codeberg](https://codeberg.org/blocksds).
    The GitHub repositories will be kept around for discoverability. GitHub
    actions and GitHub pages are still used, but the plan is to migrate away
    from them. The updating guide now has instructions on how to clone old
    versions of BlocksDS from the Codeberg repositories without using GitHub.
  - Many links have been updated or made relative so that they are more
    resilient.
  - Add more flashcarts to the list of flashcards where DLDI is verified to work
    on the ARM7. @19tracks
  - Add test to verify that C++ unhandled exceptions are handled by the callback
    defined by the C++ standard instead of just crashing. This callback has been
    added to the debugging guide as well.
  - Clarify that the bootstub field `arm7reboot` isn't used by libnds.
  - The upgrade guide and memory map documentation have been updated to mention
    that DTCM has been moved. @asie
  - The `specs` file used for ELF dynamic library files has been fixed so that
    `__sync_synchronize_none` isn't added. This was a bug added in v1.15.2.
  - Add a test that obtains the FAT short name of files.

  - Examples:

    - New example of loading 3D display lists from NitroFS.
    - New example of scrolling a 2D tiled background with a map that is bigger
      than the hardware limits.
    - New example of scrolling a 2D tiled background with a map and a tile set
      that are bigger than the hardware limits.
    - New example of scrolling a 16-bit bitmap background bigger than the
      hardware limits.
    - New example of reading firmware user settings.
    - New example that compares Z and W depth buffering for 3D graphics.
    - Fix basic dynamic library example. Also, there's a new way to keep symbols
      in the main binary based on the system used in libdragon.
    - Improve background conversion settings. We weren't using SSB layout when
      converting regular backgrounds (grit uses flat layout by default).
    - Improve the example of using libnds console windows.
    - The example of using billboards in 3D has been simplified.
    - Don't load the shininess table in 3D examples unless it's required.
    - The volumetric shadow example has been reorganized a bit.
    - Fix function name in exception handler example. @steveschnepp
    - Allow running "make clean" in version "check_in_make" example when the
      version file is missing instead of showing an error message.

  - Tutorial:

    - Add chapter about how to scroll 2D backgrounds that are bigger than the
      hardware limits.
    - Add chapter about Wi-Fi communications.
    - Add chapter about how to use the ARM7.
    - Add chapter about using the libnds console and keyboard.
    - Add chapter about integrated peripherals of the NDS as well as external
      Slot-1 and Slot-2 peripherals.
    - Add chapter about advanced 3D techniques.
    - Add chapter about optimizing code for the NDS.
    - Mention how to load 3D display lists from NitroFS.
    - Add sections about how to combine 2D and 3D graphics in the same screen.
    - Some chapters have been renamed.
    - Some links to pre-existing examples have been added in old chapters.
    - Mention how regular tiled maps are arranged in VRAM when they are bigger
      than 256x256 pixels.
    - Mention that DMA copies in the ARM9 can happen while the CPU runs as long
      as the CPU only uses ITCM and DTCM.
    - The tutorial is licensed under the license CC BY-SA 4.0 again.

### Version 1.16.0 (2025-12-25)

- libnds:

  - `glDeinit()` has been implemented. This function frees all memory used by
    videoGL and stops the 3D hardware until `glInit()` is called again.
  - `fsync()` has been implemented. `fflush()` doesn't currently guarantee a
    flush to the disk, so `fsync(fileno(fp))` can be used instead. @asiekierka
  - Function `fatGetDefaultDrive()` can now return `"nand:/"` if the application
    runs from NAND.
  - New definitions have been added for the window registers. The old ones
    didn't use the same names used by GBATEK.
  - Fix `SOUNDXCNT_VOL_DIV_x` defines.
  - Add defines `GL_TRANS_YSORT` and `GL_ZBUFFERING` for `glFlush()`.
  - Define `GL_SPECULAR_USE_TABLE` has been added so that it can be added to
    `glMaterial()` instead of using magic numbers.
  - `glMaterialShinyness()` has been deprecated. The name is a typo, and the new
    name is `glMaterialShininess()`. The old name will be kept around forever
    because too many projects use it.
  - Add warning to material `GL_SHININESS` because it isn't used for anything.
  - Align the Huffman temporary buffer to a word just in case it's needed.
  - Stop expecting a size field in the `GRF` chunk of GRF files.
  - Support `PIDX` chunks in GRF files. This is used for Tex4x4 texture format.

- DSWiFi:

  - Access points with hidden SSID (the name of the network) are now supported
    in DS mode (not in DSi mode yet). This only works for APs that send probe
    responses that contain a SSID (some APs don't, and they aren't supported).

- Maxmod:

  - Fix mode C mixer. Version 1.14.0 did a partial fix, but it didn't update
    the volume divider bits of the audio channel control register correctly.
    This bug could be seen in the `audio_modes` example.

- grit:

  - Remove size field from `GRF` chunks in GRF files. This was added by BlocksDS
    and it makes it harder to be compatible with other GRF files. Removing it
    doesn't affect anything because the RIFF chunk already has the size.
  - When exporting tiled backgrounds grit didn't check if the size of the tile
    set was too big. There was a check but it was incorrect. Now, grit will fail
    if it's trying to export too many tiles for the specified format. For
    example, affine backgrounds can only have up to 256 tiles. Previously, grit
    would export a broken tile map silently, which was hard to detect if there
    were too many similar tiles. If you were taking advantage of this broken
    check to overflow the tile index into the tile flip bits of regular maps,
    use options `-mB16:p4i12 -mRtp` to achieve the same effect.

- ndstool:

  - The CRC of the secure area wasn't calculated when generating the header.
    This is now fixed. @edo9300.
  - Support for GRF files has been removed. It was outdated and it didn't make
    sense to update it. This format was worse than PNG and BMP for static icons
    because it needs to be pre-converted by hand. Also, it didn't support
    animated icons like GIF files.

- SDK:

  - The first official logo of BlocksDS has been created. Thanks to Megan
    Gozzard.
  - A new icon has been added to the SDK to be used as default icon for all
    ROMs. The old icon file is still available for projects that depend on it,
    but it has been updated to use the new icon. Thanks to @dvdo.
  - `dprintf()` and `vdprintf()` have been added to picolibc.
  - Arguments `-std=gnu17` and `-std=gnu++17` have been removed from all default
    and template makefiles. They prevented users from changing this themselves.
  - `dldipatch` now returns the version string when it runs with argument `-V`
    (this change was applied to all other tools in version 1.15.0).

  - Examples:

    - Delete both examples about loading textures in GRF format and create a
      better example that doesn't hardcode any values (`grf_textures_nitrofs`).
    - Add example of using windows and DMA to create a circular window.
    - Add example of the material properties of 3D objects. It shows several
      combinations of properties to understand the effect they have on the
      resulting color of the polygons.
    - Add example of using the master brightness registers (not the LCD
      brightness).
    - Add example of drawing a single colored 3D quad.
    - Add example that compares modulation and decal 3D polygon modes.
    - Add example of using fog to fade 3D objects over 2D layers.
    - Add example of 3D antialiasing and edge marking.
    - Fix 3D box test example.
    - Set transparent color explicitly in grit files that convert tiled
      backgrounds. Index 0 is always transparent, so it's a good idea to tell
      grit which color to use as transparent so that we don't get surprises
      later.
    - Simplify background image used in the `bg_rotation` example. It was using
      way more tiles than the limit of 256, but it wasn't noticeable because
      many tiles looked similar.
    - Set backdrop color in some examples to black instead of leaving magenta,
      which is the transparent color of the background.
    - The graphics of the examples in the `video_effects` folder have been
      replaced by prettier images.
    - In 3D examples that draw cubes the old vertex order was incorrect (so
      culling wasn't working properly). It has been fixed.
    - A new example has been added to show how to draw a 3D cube and what's the
      effect of changing the culling setting.
    - Use GL helpers for texture coordinates instead of raw register writes.
    - Minor improvements to 3D examples.
    - The graphics files used in some 3D examples have been improved.
    - The example that loads a compressed texture has been simplified so that
      the concatenation happens at build time rather than at run time.
    - A new example has been added to show the different effects of using
      texture coordinates outside of bounds (stretch, wrap, wrap and flip).
    - Improve the example of drawing several 3D translucent objects to let the
      user break it in different ways and see the results.
    - Add an example of how to draw a polygon in which all faces are translucent
      and visible at the same time.
    - Add an example of how to use the 3D alpha test.
    - Add an example of how to draw a simple pre-converted display list.
    - Add an example of how to apply lighting to a 3D cube drawn manually. The
      previous examples used pre-converted display lists so the developer
      couldn't see the `glNormal()` commands.
    - The images used in some examples that combine 2D and 3D graphics have been
      improved.
    - In the BIOS decompression example, align the Huffman temporary buffer to a
      word just in case it's needed. Clear the destination buffer before each
      decompression to make sure that a decompression that doesn't write
      anything doesn't pass as a correct decompression. Use VRAM-safe
      compression for LZSS so that it works with WRAM and VRAM decompression
      routines.

  - Documentation:

    - The documentation has been completely reorganized. Old links to specific
      pages won't work.
    - The old Hugo theme has been replaced by one that supports different
      sections better (SDK documentation vs tutorial, for example).
    - A lot of icons and nicer formatting has been added to all the previous
      documentation. In particular, the setup instructions have been simplified.
    - The documentation now includes information about all the libraries
      provided in the BlocksDS and Wonderful Toolchain repositories. They
      weren't easily discoverable before.
    - Add a new page with documentation about filesystem support.
    - The tutorial has new sections about background and sprite extended
      palettes.
    - The tutorial has new chapters about 2D effects (blending, mosaic, etc),
      memory management, and 3D.
    - The tutorial has been merged into the SDK repository to unify the
      documentation of BlocksDS.
    - The tutorial is now licensed under the license CC BY-NC-SA 4.0.

  - Tests:

    - Make DLDI-on-ARM7 test work in DSi Slot-1 flashcarts.

### Version 1.15.7 (2025-11-29)

- libnds:

  - Add a wait loop to `systemReboot()` to give the power management hardware
    enough time to do the reboot (before `systemShutDown()` is called, which is
    faster to act).
  - Update FatFs to version R0.16p1.

- DSWiFi:

  - `gethostbyname()` has been marked as deprecated. This function only returns
    IPv4 addresses and it's deprecated in the libraries of modern systems. You
    should use `getaddrinfo()` instead, which returns IPv4 and IPv6 addresses.
    That way applications will be future-proof.
  - A new flag called `WFLAG_APDATA_CONFIG_IN_WFC` has been added to
    `Wifi_AccessPoint.flags` to tell the developer that the access point has
    been configured in the WFC settings.
  - `Wifi_ConnectWfcAP()` has been implemented. This function allows the user to
    select one of the APs configured in the WFC settings instead of connecting
    to the first one that the library finds. Previously you could only use
    `Wifi_ConnectSecureAP()`, which forces you to provide the password instead
    of reading the data stored in the WFC settings. Now you can use either
    function depending on whether you want to use the WFC settings or a
    different password.

- Maxmod:

  - `mmInitNoSoundbank()` has been improved to initialize the pointer to the
    soundbank to `NULL` for clarity. This wasn't causing any issue because the
    number of songs and samples was correctly initialized to 0.

- SDK:

  - The documentation about using filesystems has been improved a lot.
  - Improve synchronization of ARM9 and ARM7 CPUs before the ARM7 is allowed to
    enter `main()`. In very rare cases, if the user modified `REG_IPC_SYNC` too
    soon inside `main()` the ARM9 synchronization code would never see the
    message from the ARM7 allowing it to continue and it would hang.
  - All DSWiFi examples have been updated to stop using `gethostbyname()` and to
    use `getaddrinfo()` instead. One of the examples has been moved to the
    `tests` folder to make sure we can still test `gethostbyname()` in the
    future (the plan is to keep it and discourage its use, not to remove it).
    Now all examples support IPv4 and IPv6 as recommended.
  - The DSWiFi examples have been updated to use `Wifi_ConnectWfcAP()` in
    addition to the other functions to connect to access points.

### Version 1.15.6 (2025-11-12)

- libnds:

  - Fix `pianoIsInserted()` always returning `false`. @exelotl
  - Fix sound playback helpers not starting or stopping sounds when requested.

- DSWiFi:

  - Fix race condition when writing packets to the IPC RX/TX circular buffers
    that could cause a crash in the library.

- SDK:

  - Fix the timer index used for RTC on the ARM7 in the ARM9+ARM7 template.
  - Fix `make clean` target in the examples that use Mbed TLS or libcurl. It
    used to cause an error if the libraries weren't present in the system.
  - The documentation about multithreading locks has been updated.

### Version 1.15.5 (2025-11-01)

- libnds:

  - Split `systemShutDown()` to create `systemReboot()`.
  - Clean power management definitions.
  - Un-deprecate ` glTranslate3f32()` because it's used in several projects.
  - Stop writing the NAND CID to arbitrary RAM addresses used by the official
    SDK but not by BlocksDS. @edo9300
  - Stop writing to `REG_VCOUNT` during initialization of the ROM. Thanks to
    @TuxSH for finding the original bug.
  - Add global timer definitions so that other libraries know which timer they
    can use.
  - Ensure that file descriptors passed to `truncate()` are valid FAT
    descriptors.

- DSWiFi:

  - Drop lwIP packets if there isn't enough RAM to allocate a buffer for them
    (instead of crashing in an `assert()`).
  - Add a workaround to prevent IPC buffer overflows.

- SDK:

  - Use the new libnds timer defines in ARM7 templates and examples, as well as
    in DSWiFi, Maxmod and LibXM7.
  - Fixed the orientation of normals for planes in the volumetric shadow
    example. @Mori-TM
  - Improve exit-to-loader test.

### Version 1.15.4 (2025-10-19)

- libnds:

  - `glTranslate3f32()` has been converted from a define to a `static inline`
    function. The define could cause issues if someone was creating a C++
    wrapper with the same name, for example.

- DSWiFi:

  - Don't crash on an `assert()` when sending fragmented lwIP packets.

- SDK:

  - Support unusual `main()` prototypes with 3 arguments instead of two. The
    third argument is set to `NULL`.

### Version 1.15.3 (2025-10-17)

- DSWiFi:

  - IPv6 support has been added. The `ASSOCSTATUS_DHCP` state now waits for an
    IPv4 or an IPv6 address to be available (normally IPv4 is available first).
    Function `Wifi_GetIPv6()` has been added, which lets the caller check if
    there is an available IPv6 address for the DS.
  - In DS mode, only send data packets to the ARM9 by default. Previously all
    management packets were being sent.
  - In DS mode, send multicast packets to lwIP. Previously only packets
    addressed to the console or to the broadcast address (FF:FF:FF:FF:FF:FF)
    were sent to lwIP, which prevented DHCPv6 from working, for example.
  - TX packets generated by lwIP and passed to DSWiFi weren't handled correctly
    if they were in a fragmented `pbuf`. This has been fixed.
  - Fix implementations of `ioctl()` and `fcntl()`, as well as the defines
    `O_RDONLY`, `O_WRONLY`, `O_RDWR` and `O_NONBLOCK`.

- SDK:

  - Added a new package with libcurl named `blocksds-libcurl`.
  - Added a new example of how to use libcurl with BlocksDS.
  - Improve documentation of exception handler example.
  - Add a bloom example based on the original demo by Bluescrn.
  - Mention the multiple ARM7 cores in the migration guide.
  - Support edge-triggered rumble cartridges in the Slot-2 example.

### Version 1.15.2 (2025-10-14)

- libnds:

  - Fix mounting filesystems in SD cards with multiple partitions. This affected
    DeSmuME, for example. @edo9300

- DSWiFi:

  - A potential buffer overflow has been fixed in the DSi RX/TX queues.
  - The DS RX/TX queues that transfer packets between the ARM9 and ARM7 have
    been rewritten to behave like in DSi mode. Now packets are written to the
    circular buffer one after the other, but they are never cut into two parts
    when the end of the buffer is reached. This guarantees that packets are
    always stored in one piece, which means that the ARM9 can avoid doing an
    extra copy to concatenate both parts, making communications faster.
  - In DS mode packets are now read from/written to MAC RAM using DMA for extra
    speed and simplify the code.
  - Now that packets are always stored in one piece, it isn't needed to use
    `Wifi_RxRawReadPacket()` to copy them to a user-allocated buffer. Function
    `Wifi_RxRawReadPacketPointer()` has been implemented as an alternative. It
    returns an uncached pointer to the packet in RAM. Please, check the
    documentation for advice on how to use them.
  - Improve random number generation. Previously, in DS mode, `W_RANDOM` was
    used for WEP seeds, a bad handmade RNG was used for WPA2 handshakes, and
    `rand()` was used in Mbed TLS instead of hardware entropy collection. A new
    system has replaced all of them. It constantly collects randomness from
    different events and updates a seed that is used to seed a xorshift32
    generator.  It isn't super secure because there is no real source of
    randomness on the DS, but it's better than the previous systems.
  - The `Wifi_TxHeader` and `Wifi_RxHeader` structs are now private. They are
    never required by user code, and there is no equivalent in DSi mode, so it's
    better to hide them.

- SDK:

  - Fix linker warning about the implementation of `__sync_synchronize`. Thanks
    to @asiekierka for the workaround.
  - In a DSWiFi example some missing instructions have been added to the console
    output.
  - The SSL DSWiFi example has been updated with more test websites.

### Version 1.15.1 (2025-10-09)

- DSWiFi:

  - In the ARM7, Mbed TLS has been moved to twl sections. This code is only
    required to connect to WPA2 networks.
  - Transfer of data between DSWiFi and lwIP in the ARM9 has been fixed. The way
    `pbuf` structs were managed was incorrect, and caused frequent assertion
    panic screens.
  - Some missing defines have been added to public DSWiFi headers.
  - Some settings have been changed in lwIP (for example, to increase the number
    of available simultaneous sockets).

### Version 1.15.0 (2025-10-07)

- libnds:

  - Fix reading console ID with `SCFG_ROM` registers disabled. @edo9300
  - Ensure crypto has been initialized when a NAND read/write command is
    received in the ARM7. @edo9300
  - Support using `write()` to send text to the console with file descriptors
    `STDOUT_FILENO` and `STDERR_FILENO`.
  - Fix potential cache corruption caused by `DC_InvalidateRange()` in
    `readFirmware()`. It has been replaced by `DC_FlushRange()`, and all calls
    to `DC_InvalidateRange()` have been removed. For more details, check Cearn's
    articles [here](https://www.coranac.com/2009/05/dma-vs-arm9-fight/) and
    [here](https://www.coranac.com/2010/03/dma-vs-arm9-round-2).
  - Add some missing SCFG and NDMA register definitions.
  - Add no$gba debug register definitions (also used in melonDS).
  - Simplify no$gba message print on the ARM9 (melonDS doesn't support the
    simplified system on the ARM7).

- DSWiFi:

  - Add new DSi mode driver with support for Open, WEP and WPA2 networks.
    @ShinyQuagsire23 is the original author of the driver. It has been
    extracted from [dsiwifi](https://github.com/shinyquagsire23/dsiwifi) and
    modified to integrate it with the previous DSWiFi code.
  - This driver can be enabled by passing `WIFI_ATTEMPT_DSI_MODE` as one of the
    flags to `Wifi_InitDefault()`. It's also possible to use `WIFI_DS_MODE_ONLY`
    to force DS mode even on DSi consoles (this is the default setting).
  - The new DSi driver doesn't support NiFi mode, it's only available in
    backwards-compatible DS mode.
  - The library now reads all Access Points configured in the WFC settings of
    DSi consoles. It uses them even in backwards-compatible DS mode (but it
    ignores access points that use WPA).
  - `Wifi_ConnectAP()` has been deprecated, `Wifi_ConnectSecureAP()` supersedes
    it. It's more convenient because it takes as input a key and key length
    instead of a key and hardware definitions. It supports WPA, WEP and open
    networks.
  - The code on the ARM7 side is now divided into two parts. One of them is for
    DS mode, which is always loaded. The other one is for the DSi driver, which
    is only loaded to RAM in DSi mode. Some code can be shared between both
    modes, but not much.
  - The code has been refactored a lot. The `WIFI_MODE`, `WIFI_AUTHLEVEL` and
    `WIFI_CONNECT_STATE` state machines are now decoupled and they can't
    directly change the state of other state machines, making it easier to
    understand the execution flow.
  - The internal IPC code of the library has been simplified. Several status
    flags have been removed as they are no longer needed.
  - `Wifi_FindMatchingAP()` has been simplified. It now only checks the BSSID
    and SSID of the reference AP we're looking for.
  - Some new fields related to the security of the AP have been added to struct
    `Wifi_AccessPoint`. Also, field `rssi` is now signed instead of unsigned.
  - Mbed TLS 3.4.6 has been added to the repository. This is required by the
    WPA2 handshake code. The license has been added to the repository, and the
    SDK documentation has been update to mention the new requirements.
  - Flag `WFLAG_APDATA_ADHOC` no longer works as ad hoc mode support has been
    removed (this is different from multiplayer mode, that's still supported).
    Field `macaddr` has been removed from struct `Wifi_AccessPoint`.
  - Unused define `WFLAG_APDATA_SHORTPREAMBLE` has been removed.
  - The strings of `ASSOCSTATUS_STRINGS` have been modified to make them useful.
  - The network interface (netif) used by lwIP is now set down when the WiFi
    connection is lost and set up when the console connects to an access point.
    This helps lwIP do some things better, like DHCP.
  - Scan mode is now a bit faster in DS mode, the library stays for a shorter
    period of time in each channel.
  - A few definitions and structs have been added to the public headers, as well
    as `freeaddrinfo()` and `getaddrinfo()`.

- SDK:

  - Improve SDK version string generation. The makefiles of all tools (except
    for `dldipatch`) have been modified to use the value of `VERSION_STRING`
    provided by the user. If the string is not provided, it tries to generate a
    version string in 2 different ways. If that fails, it defaults to "DEV".
  - Added a prototype Mbed TLS 3.6.4 package to the pacman repository. Note that
    the entropy generation isn't correct, so don't use this for any application
    that requires security for now!
  - All tools (except for `dldipatch`) now accept a `-V` flag. When the tools
    are run with `-V` they print the version string and exit right away. This
    flag has been selected because some tools were already using `-v` for other
    purposes (like verbose output).
  - The file `$BLOCKSDS/version.txt` will now contain the value of
    `VERSION_STRING` generated when building BlocksDS instead of the commit ID.
  - Update license information about DSWiFi.
  - To reduce the size of NDS ROMs the default ARM9-only Makefile now uses the
    default ARM7 core with maxmod but without DSWiFi. Programs that require
    DSWiFi need to select the right core by adding this line to the Makefile:
    `ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_dswifi_maxmod.elf`
  - Examples:

    - New example that lets you display the photos stored in the NAND of a DSi
      console. @edo9300
    - The DSWiFi examples have been updated to use DSi mode and connect to WPA2
      networks whenever possible.
    - There's a new example to show how to use the new version check helpers.

### Version 1.14.2 (2025-09-17)

- libnds:

  - Improve error checking in `nitroFSInit()` when using official card commands
    to access NitroFS. `nitroFSInit()` now reads the new magic string stored by
    ndstool in the NDS ROM to check that the cartridge data can be read. The
    previous system was incorrect because the ROM header can't be read after the
    initial load of the ROM.
  - Prevent changing the filesystem label of DSi NAND partitions with
    `fatSetVolumeLabel()`. @edo9300
  - Add support for the photo partition of the DSi NAND. @edo9300
  - Save some RAM related to FatFs structs by moving them to TWL RAM. @edo9300
  - Some minor code cleanup.

- DSWiFi:

  - Implemented `inet_aton()`, `inet_addr()`, `inet_ntop()` and `inet_pton()`.
  - DSWiFi now prevents lwIP from updating its state before being connected to
    an access point.
  - Some minor code cleanup.

- ndstool:

  - Add a magic string after the FAT filesystem table. This string can be used
    by libnds to check that card commands can read the cartridge data correctly.
  - The unit code and title ID of the DSi ROM header can now be set by the user
    independently.
  - The default title ID for DSi ROMs is now the DSiware code rather than the
    DSi gamecard code. This is a compatibility break with older versions. To get
    the same result as previous invocations of ndstool you need to use the
    argument `-u 00030000`. If you were using a different title ID already now
    you will need to specify the unit code. For example, `-u 00030004` now
    becomes `-u 00030004 -uc 3`, and you can skip the `-u 00030004` because
    that's the new default value.

- SDK:

  - NitroFS now works when ROMs are loaded from Unlaunch (with some limitations,
    paths can only be up to 0x40 characters long, and file/folder names are in
    8.3 name format). Thanks to @edo9300 for his device list support additions
    and his suggestions for ndstool.
  - The example that accessess all filesystems has been improved to check the
    `nand2` filesystem as well.

### Version 1.14.1 (2025-09-10)

- libnds:

  - NitroFS now detects failures during initialization. `nitroFSInit()` has been
    cleaned and documented. Normally, `nitroFSInit()` tries to open the NDS ROM
    as a file, then it tries to read NitroFS from Slot-2 cartridge memory, and
    then it falls back to cartridge commands. There were no checks to verify
    that cartridge commands worked.
  - The exit-to-loader system has been slightly modified to increase
    compatibility with loaders that don't determine the size of DSi RAM
    correctly. The compatibility break happened in Version 0.13.0.
  - `keysCurrent()` has been marked as deprecated. `keyboardUpdate()` has been
    modified to use `keysHeld()` instead. This isn't a new break, this just adds
    a warning for users of BlocksDS. The break happened in Version 0.13.0.
  - Function `dlopen_FILE()` has been introduced. It works like `dlopen()`, but
    it takes a `FILE` handle as input instead of a path. This is useful to load
    dynamic libraries that are already in RAM instead of in the filesystem.
  - The check that verifies that the IPC transfer region fits in memory has been
    fixed to not overlap the following memory regions.
  - Card functions now use the right `CARD_` defines. @lifehackerhansol

- DSWiFi:

  - Some minor improvements to the intergration with lwIP.
  - Enable and fix some compiler warnings.

- LibXM7:

  - Enable and fix some compiler warnings.

- grit:

  - Fix `dib_pixel_replace()` for 32-bit values.
  - Added some missing `break` statements.
  - Enable and fix some compiler warnings.

- mmutil:

  - Enable and fix some compiler warnings.

- SDK:

  - Document more of the behaviour of the exit-to-loader process of the NDS
    Homebrew Menu and the bootstub struct.
  - Enable and fix some compiler warnings in dsltool, teaktool and mkfatimg.

### Version 1.14.0 (2025-09-06)

- libnds:

  - Added a new driver to read the NAND filesystem using standard filesystem
    functions (like `fopen()` and `fread()`). The NAND filesystem is normally mounted in
    read-only mode, but developers can enable writing to it if required. This is
    done so that the contents of NAND are protected by default. @edo9300
  - Fix regression causing `keysDownRepeat()` not report keys on their first
    press. @edo9300
  - Improve accuracy of `dotf32()` and `crossf32()`. In ARM mode their
    performance has increased. `crossf32()` is now always built as ARM.
    @Kuratius
  - Fix a bug that caused `rmdir()` to be unable to remove empty directories
    (because they still contained entries `"."` and `".."`). Thanks to @edo9300
    for the report and @asiekierka for the fix.
  - Added `fatGetVolumeLabel()` and `fatSetVolumeLabel()`. @asiekierka
  - Added `SDMMC_getCidRaw()`. @edo9300
  - Add basic counting semaphore helpers for the cothread module.
  - Implement `cothread_yield_signal()` and `cothread_send_signal()` to allow
    threads to sleep until a user-defined event is sent to the scheduler. If all
    threads are waiting for signals or interrupts the CPU will enter low-power
    mode.
  - Mutexes and semaphores now use signals to yield and to notify other threads
    of changes to their state.
  - Add a function to create an `argv` struct if the program is running on DSi,
    the loader hasn't provided a valid `argv` struct, but there is a valid
    device list. @edo9300
  - Replaced old FIFO IRQ defines by the new ones.
  - Some warnings have been fixed.

- DSWiFi:

  - Migrate from sgIP to lwIP. lwIP is being maintained, and it is used by lots
    of other projects, which means it has been tested properly. It also supports
    more features than sgIP.
  - This migration makes the size of NDS ROMs increse, so the build system of
    DSWiFi now creates new releases of the library without lwIP. They are useful
    for developers that only want to use the local multiplayer (NiFi) features
    of DSWiFi. The new library archives are called `libdswifi9_noip.a` and
    `libdswifi9d_noip.a`.
  - One big difference is that programs using DSWiFi will need to use
    threads. Instead of using `swiWaitForVBlank()` they will need to use
    `cothread_yield_irq(IRQ_VBLANK)`, for example. If they have a loop where
    they call `recv()` they will also need to call `cothread_yield()` at
    some point in the loop.
  - Functions `write()`, `read()` and `close()` now work with socket file
    descriptors.
  - Functions `readv()`, `writev()`, `recvmsg()` and `sendmsg()` have been
    implemented.
  - Some warnings have been fixed on ARM9 code.

- Maxmod:

  - `mmPlayModule()` has been deprecated because its name is misleading and it
    expects you to pass the address of the MAS file with an offset. The new
    function `mmPlayMAS()` replaces it. It doesn't require the offset, and it
    has a name more descriptive. `mmPlayMAS()` is also available in the ARM9,
    not just the ARM7.
  - Fix mode C mixer. Sounds didn't end until they were stopped manually, not
    when they reached the end of their sample.
  - Some small optimizations. @GValiente
  - Document some parts of the code.

- mmutil:

  - Make the output less verbose by default.
  - In module files, if a pattern uses an invalid instrument (with a sample of
    length zero), the instrument is now removed from the pattern before being
    exported. This prevents crashes on GBA when playing songs with invalid
    instruments. A warning is printed for each instance of invalid instruments
    being used.
  - In module files with instrument note maps (supported by IT and XM) mmutil
    now checks that the samples used in all note map entries are valid. If not,
    a warning is printed and it is set to 0. The warning is only printed once
    per sample per instrument.
  - Prevent mmutil from exporting more than 200 pattern orders for modules. The
    MAS format is hardcoded to 200 pattern orders, so any module that has more
    entries than that will be clamped and mmutil will print a warning.

- SDK:

  - In the crt0 of the ARM9, generate an `argv` struct if the application is
    running on a DSi, there is no valid `argv` provided by the loader, but there
    is a valid device list. @edo9300
  - Add example of how to play MAS files with Maxmod manually without a
    soundbank.
  - Improve example `nitrofs_and_fat` to also display the contents of the NAND
    filesystem. It has been renamed to `all_filesystems`.
  - Update DSWiFi examples to work with the new version of DSWiFi.
  - Add example of how to wait for signals in multithreading applications.
  - Add test of setting and getting filesystem labels.
  - Allow building all examples and tests in parallel. @steveschnepp

### Version 1.13.1 (2025-08-20)

- libnds:

  - The detection of the official Slot-2 rumble pak (NTR-008) has been fixed. It
    used to be detected as a SuperCard. Also, the rumble API of libnds is now
    more flexible when detecting the type of activation of rumble. @asiekierka
  - The enum of IPC commands used by DSWiFi has been moved from libnds to DSWiFi
    and made private.
  - The system monitor of DS debugger units is now preserved during the startup
    process of libnds. The last 512KB of RAM are reserved so that the heap can't
    grow too much and overwrite them (they can be used again if the developer
    manually calls `reduceHeapSize(0)`). Additionally, libnds won't setup an
    exception handler if it detects a debugger unit. The developer has to do it
    manually by calling `defaultExceptionHandler()`. Thanks @Gericom for the bug
    report.

- Maxmod:

  - Fix instruments with panning and pitch envelope enabled at the same time.
    Previously, the panning envelope was used for the pitch envelope by mistake.
  - On GBA now `mmInit()` and `mmInitDefault()` return error if the number of
    requested channels is bigger than 32. This wasn't supported anyway, and it
    would have silently failed if allowed.
  - The memory used by the panning slide VCMD on XM modules was using the volume
    slide memory when panning to the right (it used the right memory when
    panning to the left).
  - The memory entries used by effects and volume effects has been documented.
  - The IPC command for the ARM9 `mmReverbConfigure()` function has been
    simplified. It will now send all parameters in all cases, but this is what
    users will be using in most cases. In exchange for this, the function
    becomes a lot smaller and easier to maintain.
  - Check a few TODO notes and fix them (or remove them if they didn't need any
    work).
  - In the GBA port, move a function outside of IWRAM. This brings down IWRAM
    usage to a size lower than the ASM version of Maxmod, and it doesn't affect
    performance in a noticeable way. @aronson
  - Remove `always_inline` attribute from some functions to fix a build error
    with clang. @GalaxyShard
  - In DS mode, using Maxmod commands before initializing it will now show a
    crash error. This is more informative than simply ignoring commands.
  - A critical bug has been fixed on the ARM7. In some cases, it was possible
    for the ARM7 message handler to be interrupted while editing the state
    of the circular buffer. This would leave the buffer in an inconsistent state
    and make the ARM7 treat uninitialized values in memory as legitimate ARM9
    commands, causing crashes. Thanks to @pyramidensurfer for a test that
    managed to reproduce the error reliably.
  - The ARM7 communications code is now built as Thumb instead of ARM to save
    space.
  - The GBA version of Maxmod is now built with a format of debug symbols that
    no$gba can understand.

- DSWiFi:

  - The enum of IPC commands used by DSWiFi has been moved from libnds to DSWiFi
    and made private. Some commands weren't used and they have been removed.
  - `Wifi_InitDefault()` now takes an int as argument instead of a bool. This
    lets the function get more flags in the future if they are implemented. Old
    C code using true or false will still work.
  - Lots of functions have been made private: Everything that has to do with
    manual initialization and synchronization between CPUs. Making this code
    private gives DSWiFi more flexibility to refactor the code.
  - The initialization code of the library has been cleaned up and simplified.
  - It is now possible to deinitialize DSWiFi with `Wifi_Deinit()`. This will
    keep the sgIP memory pool still in the heap, but it will free all other
    resources. sgIP can't be reinitialized safely at the moment.
  - `Wifi_InitDefault()` now accepts flags `WIFI_DISABLE_LED` and
    `WIFI_ENABLE_LED` to let DSWiFi know if it can control the LED blinking or
    not. By default, the LED is controlled by DSWiFi.
  - `Wifi_InitDefault()` now accepts flags `WIFI_INTERNET_AND_LOCAL` and
    `WIFI_LOCAL_ONLY`. It makes it possible to initialize DSWiFi without sgIP if
    the game isn't going to connect to the Internet. This saves over a 100 KBs
    of RAM in games that only want to setup a local multiplayer game. DSWiFi can
    be de-initialized and re-initialized in "local only" or "internet and local"
    modes whenver your application requires it. The documentation has been
    updated to reflect the new improvements.
  - Some static arrays used by sgIP are now allocated dynamically when the
    library is initialized. They are also freed when it is de-initialized.

- mmutil:

  - Change version number. Now it's set from the environment instead of a
    hardcoded variable in the Makefile.
  - Fix pattern flags when notes have non-empty volume. This bug was introduced
    in version 1.12.0. Thanks @GValiente for the bug report and @asiekierka for
    the help.

- SDK:

  - The local multiplayer example of DSWiFi now initializes DSWiFi without sgIP
    so to save RAM.
  - Use C23 and C++23 to build all the ARM libraries.
  - GCC has been patched to always build `__aeabi_lmul` in ARM mode, even for
    Thumb targets. This always leads to smaller and faster 64-bit multiply
    operations. @asiekierka
  - picolibc has been updated with minor fixes to the `printf` function family.

### Version 1.13.0 (2025-08-11)

- libnds:

  - A new function to control the LCD backlight level has been implemented,
    `systemSetBacklightLevel()`. It works on DS, DS Lite and DSi.
  - Add a helper to set the master sound volume from the ARM9 called
    `soundSetMasterVolume()`.
  - videoGL functions now copy textures and palettes to VRAM using `memcpy()`
    instead of DMA copies. This will allow interrupts to happen while the copy
    is taking place instead of blocking the interrupts.
  - FatFs has been updated to R0.16. Also, `stat()` now returns the actual
    creation timestamp of the file instead of using the time of the last access
    or modification. @asiekierka
  - libnds now checks that TLS isn't used from IRQ handlers. This is only
    checked in debug builds of libnds because it would affect performance of
    some applications.
  - Add support for compile-time evaluation of the `math.h` functions. @Kuratius
  - `errno` handling has been fixed in `scandir()`. @shinyquagsire23
  - Fix memory leak in `open()` when a file is failed to be opened.
    @shinyquagsire23
  - Return 0 as modification and access dates of NitroFS files instead of
    leaving the fields uninitialized.
  - Don't clear `errno` in `readdir()`. @asiekierka
  - Add new ARM7 audio defines that are less confusing than the previous ones.
    They are based on the names used by GBATEK. The audio helpers of libnds now
    use the new defines.
  - The FatFs submodule link has been changed. If you want to update your
    current clone of BlocksDS you will need to manually edit
    `.git/modules/libs/libnds/modules/fatfs/config` and change the URL to
    "blocksds" instead of "WonderfulToolchain". You can also do a fresh clone.
  - Some Doxygen comments with missing information have been completed.
  - The internal function `vramGetBank()` has been improved with error checking.
  - Some videoGL code has been documented.

- Maxmod

  - The port to C has been completed. The only code left in assembly is the one
    that does software audio mixing on the GBA and the ARM7 of the DS. All of
    the definitions to access structures from assembly code have been deleted
    (except for the ones needed for the software mixing code).
  - Some functions now return error codes instead of `void`: `mmInit()`,
    `mmInitDefault()`, `mmInitDefaultMem()`, `mmLoad()`, `mmUnload()`,
    `mmLoadEffect()` and `mmUnloadEffect()`.
  - In the GBA port Maxmod can now be deinitialized with `mmEnd()`. This isn't
    possible on DS yet.
  - Helpers `mmGetModuleCount()` and `mmGetSampleCount()` have been added to get
    the number of modules and samples available in the loaded sound bank. They
    are available from both CPUs. Previously, it was only possible on the ARM9,
    and only by accessing internal variables of Maxmod.
  - The following functions now check if the provided ID is out of bounds:
    `mmEffect()`, `mmEffectEx()`, `mmStart()`, `mmJingle()`, `mmLoad()`,
    `mmUnload()`, `mmLoadEffect()` and `mmUnloadEffect()`.
  - All arrays have been marked as `const`. Some functions have been moved back
    from IWRAM to ROM. This has no effect in the DS port, but it helps the GBA
    port reduce IWRAM usage.
  - Several comments have been added to the code.
  - The code now uses the struct definitions of the headers instead of using
    magic numbers and assembly defines. Several variables have been modified to
    use the right types (for example, instead of using a `void` pointer, they
    use now pointers to the right type of struct).
  - A small bug when handling module channel bflags has been fixed.
  - Fix the way in which the code that handles DCT accesses the instrument note
    map. This is a bug carried on from the assembly code.
  - `mmSetPosition()` is now available on the DS, not just the GBA.
  - `mmJingleStart()` and `mmJingleStop()` have been implemented. They behave
    like `mmStart()` and `mmStop()`, so now jingles can also be played in a loop
    and they can be stopped at any point.
  - `mmJinglePause()` and `mmJingleResume()` have been implemented.
  - `mmJingleActive()` has been implemented.
  - `mmPosition()`, `mmJingle()` and `mmActiveSub()` have been deprecated. Use
    `mmSetPosition()`, `mmJingleStart()` and `mmJingleActive()` instead.
  - `mmGetPosition()` and `mmGetPositionRow()` have been implemented on the
    ARM9. The ARM7 refreshes the position once per frame, so the tick counter
    can easily skip values from the point of view of the ARM9. For that reason,
    `mmGetPositionTick()` hasn't been implemented.
  - Sound effect handling has been heavily refactored. The ARM7 code that
    creates and reuses handles is now cleaner. The code that synchronizes the
    state of the sound effects from the ARM7 to the ARM9 has been removed. Now,
    the ARM9 sends messages to the ARM7 and it waits for the ARM7 to send the
    resulting handle to the ARM9. The previous system generated handles on the
    ARM9, which could cause channels to become permanently marked as "busy" on
    the ARM9 even if they were free on the ARM7.
  - `mmEffectCancel()` and `mmEffectCancelAll()` now work properly on DS.
  - `mmEffectCancelAll()` can now stop released sound effects.
  - `mmEffectRelease()` now has a big warning in the documentation mentioning
    that any effect that has been released can only be stopped by itself, by
    another effect or module, or by `mmEffectCancelAll()`. It can't be stopped
    by `mmEffectCancel()`.
  - A bug has been fixed where there could be memory corruption if a new active
    channel was requested but no more channels were available.
  - In the documentation, create individual section for functions related to
    jingles. Keeping them in a different page than the functions for the main
    module means it's easier to see the limitations of jingles.
  - Events of type `MMCB_SONGMESSAGE` now include the layer (`MM_MAIN` or
    `MM_JINGLE`) as part of the data passed to the callback. This is a
    compatibility break, but it's very unlikely that anyone is getting events
    from a jingle, so it's very unlikely to break any project. Events are rarely
    used, so the probability of ever finding a compatibility issue is almost 0.
  - Fix a crash that would happen when playing modules or jingles with more
    channels than allocated by Maxmod. Now, when Maxmod detects that the module
    (or jingle) tries to use a channel that is outside of the limits, it will
    just stop the song.
  - `mmSetPatternEx()` has been implemented, which lets the caller specify the
    new pattern order and row, not just the order like with `mmSetPattern()`.
  - Build library with `-Os` instead of `-O2` in the ARM7 of the NDS to save
    memory.

- mmutil:

  - Some error checks have been added to prevent crashes if files can't be
    opened or an output path isn't provided. The application will now exit
    gracefully.
  - Some magic numbers have been replaced by defines extracted from Maxmod. The
    code has been documented a bit.
  - Some warnings have been fixed.
  - The code has been reorganized. Variables now have reduced scopes instead of
    having whole functions as their scope.
  - The command to build NDS test ROMs has been fixed in the documentation.
  - The names of the temporary files created by the tool is no longer hardcoded.
    This makes it possible to execute mmutil multiple times from the same folder
    without conflicts.

- DSWifi:

  - Update instructions of how to enable debug output.
  - Build library with `-Os` instead of `-O2` to save memory.

- LibXM7:

  - Use new libnds ARM7 audio defines.

- SDK:

  - GCC has been updated to version 15.2.0 and binutils has been updated to
    version 2.45. @asiekierka
  - The default makefiles now print the mmutil command in verbose mode (`V=`).
  - The documentation now has a note about symlinks not working with MinGW.
  - Some Maxmod examples have been improved.
  - An example has been added to show how to set the LCD brightness level on
    different DS models.

### Version 1.12.0 (2025-07-12)

- libnds:

  - Rename symbols of FatFs inside libnds so that users can have their own copy
    of FatFs. @asiekierka
  - Improve `normalizef32()`: Fix normalization of large and small vectors and
    optimize its performance. @Kuratius, @19tracks
  - Fix base address of the bootstub struct.
  - Clarify documentation about how `keysDownRepeat()` works.
  - Move some key state handling to critical sections to prevent race
    conditions.
  - Fix implementation of `swiIntrWait()` on both CPUs. It has been rewritten in
    C and moved to the common folder so that both CPUs use the same
    implementation.
  - Two defines have been added for `swiIntrWait()`: `INTRWAIT_KEEP_FLAGS` and
    `INTRWAIT_CLEAR_FLAGS`.
  - Improve FIFO communications code:

    - In FIFO wait loops, don't discard current interrupts flags when calling
      `swiIntrWait()`. If a FIFO interrupt has happened, exit the wait loop
      right away.
    - In `fifoWait*()`, check `REG_IME` before calling `swiIntrWait()`. If
      interrupts are disabled, skip the wait. `swiIntrWait()` enables interrupts
      internally, and this may be an issue for code that relies on interrupts
      being disabled. The only side-effect of not calling `swiIntrWait()` is
      that the CPU won't be able to enter low-power mode.
    - Fix some race conditions by moving some code and checks to critical
      sections.
    - Add some new definitions related to FIFO interrupts that are clearer than
      the previous ones.
    - Prevent deadlocks in some situations. For example, if the software RX
      queue was almost full, the hardware RX queue is half emptied in the IRQ
      handler, but it can't be completely emptied, the FIFO code would never
      check the hardware RX queue again. There were similar situations with the
      TX queue. The new code adds checks for the RX and TX hardware queues in
      some other places (like `fifoCheck*()` or `fifoInternalSend()`) that are
      likely to be executed in any potential user wait loop.
    - The FIFO buffer has been renamed to global FIFO pool. The send and receive
      queues have been renamed to RX and TX queues.
    - Fix global pool corruption when the pool got filled with packets that
      hadn't been handled. The code that allocates and frees blocks from the
      pool can't handle the situation in which zero blocks are left, so the new
      code makes sure that there is always at least one free block in the pool.
    - The code has been documented, and things like the global pool of blocks
      have been refactored to be much clearer.
    - Unknown system FIFO commands will now crash the application instead of
      being ignored.

  - Improve cothread system:

    - Show a crash message when trying to remove a nonexistent cothread context.
    - Optimize `cothread_yield_irq()`.
    - Prevent `cothread_yield()`, `cothread_yield_irq()` and
      `cothread_yield_irq_aux()` from inside  interrupt handlers. Instead of
      yielding, `cothread_yield()` returns right away, and the others call
      `swiIntrWait()` instead.
    - `swiIntrWait()` is now only called if `REG_IME=1`. If not, it is skipped.

  - Refactor global IRQ handler:

    - Remove the `irqDummy()` function, use `NULL` pointers instead.
    - Use fewer cycles to exit the handler when there isn't an user interrupt
      handler assigned to the interrupt.
    - Optimize code that wakes up threads waiting for an interrupt, preventing
      racen conditions.

  - Compile `getHeap*()` functions on the ARM7 too. @asiekierka

- Maxmod:

  - Fix Portamento + Volume Slide effect.

- Grit:

  - Crash if mode append is selected but it's not allowed due to other settings.
    In the past, grit would just overwrite the invalid setting without warning
    the user.
  - Add note to the documentation about how it is better to reduce quality of
    graphics before passing them to grit than to let grit reduce the quality.

- SDK:

  - Documentation:

    - Add a section to the "Usage notes" page about how to move the DTCM user
      variables to the end of DTCM using the `__dtcm_data_size` symbol.

  - Examples:

    - Fix example of streaming audio with Maxmod. Instead of reading the file
      from the Maxmod callback handler (which is inside an interrupt handler)
      the example now keeps a circular buffer. The main loop writes new data
      read from the file and the interrupt handler reads the data and sends it
      to Maxmod.
    - Add example of displaying a 4 BPP tiled background. Rename the previous
      `bg_regular` example to `bg_regular_8bit` to clarify that it loads a 8 BPP
      tiled background.
    - Add example of creating an FPS counter.
    - Add example of how to use the VBL interrupt.
    - Improve C++ example to also run on the ARM7.
    - Add example of how to use DMA to do HBLANK scroll effects.
    - Add example of how to save and load data from the filesystem.
    - Improve `key_input` example to show the values returned by
      `keysDownRepeat()`.
    - Fix build of the example that prints no$gba debug messages from both CPUs.
      Floating point support has been removed from `printf()` on the ARM7 to
      save space.

  - Tests:

    - The exit to loader test has been fixed (even though the exit code doesn't
      work properly yet).
    - Add a test to see how to exit CPU halt state with IRQs.
    - Add a test to see the effect of deleting threads in different ways.
    - Add a test to check that CPU contexts are preserved after returning from a
      cothread yield.
    - Add a test to check the behaviour of the FIFO handling code when the FIFO
      hardware and software queues are full.
    - Some test folders have been moved around for clarity.
    - Add test of using the `__dtcm_data_size` symbol.

  - Other:

    - Modify the default makefiles to allow the user to specify additional
      `LDFLAGS` when including them.

### Version 1.11.1 (2025-05-30)

- libnds:

  - Fix a bug that would crash the application if `__aeabi_atexit()` was called
    when a dynamic library isn't being loaded.

- SDK:

  - Fix linker scripts to include the picolibc hook that calls all functions
    registered with the `atexit()` family of functions. This also affected
    global destructors, which weren't called at exit. @asiekierka
  - Improve C++ example to test global destructors in addition to global
    constructors.

### Version 1.11.0 (2025-05-29)

- libnds:

  - Improve performance of camera driver significantly.
  - Support using TLS symbols from the main binary in dynamic libraries.
  - Support `R_ARM_JUMP24` relocation in dynamic libraries, which tends to be
    used for tail function calls in ARM mode.
  - Support global constructors and destructors in dynamic libraries. They are
    called when libraries are loaded and unloaded.
  - Add `dlmembase()` function to get the base address of a loaded dynamic
    library, which can be used to load the ELF file at the right address when
    debugging the program with GDB.
  - Add defines to manually place variables in ITCM.
  - The two variables placed in DTCM by the cothreads code have been moved to
    ITCM to help the stack grow (they were being placed at the start of DTCM,
    which stopped the stack from growing into main RAM).
  - Fix `grfLoadMemEx()` and `grfLoadFileEx()` when passing `NULL` in `header`.
  - A few improvements to `hw_sqrtf()`. @Kuratius
  - Minor documentation fixes. @Kuratius
  - Reintroduce list of copyright holders to the license file. @asiekierka
  - Uniformize license headers and update the list of copyright holders in the
    license file.

- Maxmod:

  - Fix some size definitions in the GBA public headers.
  - Fix memory leaks when unloading modules. @ds-sloth
  - A lot of assembly code has been converted to C, particularly code related to
    the module player and effects handling.
  - Fix bug when stopping the playback of a module. This caused noise to be
    generated in the GBA port when a song was stopped.
  - The DS programming guide has been fixed.

- mmutil:

  - Add readme to repository.

- SDK:

  - dsltool:

    - Support using TLS symbols from the main binary in dynamic libraries.
    - Support `R_ARM_JUMP24` relocations.
    - Support loading ELF files with more than 256 symbols. @jonko0493
    - Add link to documentation about relocations.
    - Support global constructors and destructors.
    - Provide `__dso_handle` in all dynamic libraries.

  - Examples:

    - Add C constructor to basic dynamic library example and improve it in
      general.
    - Add example of using C++ dynamic libraries.
    - Let user stop song in audio modes Maxmod example.

  - Other:

    - Document limitations of dynamic libraries and how to debug them.
    - Enable default exception handler in the default debug ARM7 cores.
    - Clarify hack used in the crt0 to reference some symbols and prevent the
      garbage collector of the linker from removing it.


### Version 1.10.1 (2025-04-26)

- SDK:

  - Other:

    - Global initializers have been fixed for picolibc 1.8.10.
    - Fix conflicting types when including `math.h` instead of `cmath` from C++
      files.

### Version 1.10.0 (2025-04-25)

- Maxmod:

  - Most of the files of the library have been converted from assembly to C to
    help people understand, maintain and improve the code. The remaining
    assembly code is the software mixing code of the ARM7 (on both DS and GBA
    modes) and the song player code (which is too big to convert in one go and
    it will require more work in the future). Both the GBA and DS ports have
    been tested. Thanks to @Lorenzooone for all his work!
  - Some error checks have been added to code that didn't have it (like all code
    using `fopen()`, `fread()` or `malloc()`.
  - Code that allocates memory now uses `calloc()` instead of `malloc()` to
    clear the buffer before using it.
  - The unused Value32 FIFO handler code in the ARM7 has been removed.
  - Cache management has been fixed. The cache handling functions of Maxmod were
    incorrect, and they have been removed. Now Maxmod uses the functions of
    libnds.
  - IPC code that synchronized streaming between ARM7 and ARM9 has been
    improved. Instead of using shared memory to synchronize CPUs, new FIFO
    messages have been implemented. The old code required dangerous cache
    management that could corrupt variables surounding the "ready" flag used by
    the library.

- SDK:

  - Other:

    - GCC has been updated to version 15.1.0 in Wonderful Toolchain. You can
      check the release notes [here](https://gcc.gnu.org/gcc-15/changes.html).
      An important addition is the support for `#embed`.
    - picolibc has been updated to version 1.8.10 in Wonderful Toolchain. Check
      the release notes [here](https://github.com/picolibc/picolibc/releases/tag/1.8.10).

  - Examples:

    - A new example of how to use sound effects with Maxmod has been added.
    - The Maxmod streaming example has been fixed to not hang in DSi consoles or
      DS consoles with DLDI running on the ARM7.
    - The reverb Maxmod example has bee improved with a new song that makes the
      effect more evident.
    - The "sprites" example has been renamed to "sprites_regular" for clarity.
      Also, 128 KB sprite mapping mode is now used in this example, as this is
      what most developers would want in their own code.
    - Some comments have been added to the libnds sound example.
    - A missing example description has been added.

### Version 1.9.1 (2025-04-03)

- libnds:

  - A new function has been added to reduce the heap space from the end of RAM:
    `reduceHeapSize()`.
  - The sprite mapping enums have been simplified by removing a part of the
    value that wasn't used by anything.
  - A few documentation improvements in backgrounds, sprites and FIFO
    definitions.

- SDK:

  - Documentation:

    - The memory map documentation has been updated.

  - Examples:

    - The images used in 2D sprites and backgrounds examples have been improved.
    - A new example has been added to show how to use main engine video mode 6.
    - A new example has been added to show how to use extended affine
      backgrounds. There was only an example of how to use regular affine
      backgrounds.
    - The example of sprites that use extended palettes has been updated to use
      multiple palettes per engine instead of just one.

  - Tests:

    - A new test has been added to check the bounds of the heap compared to the
      bounds of DTCM. It also checks if `reduceHeapSize()`, `malloc()` and
      `free()` interact the right way.

  - crts:

    - A very old bug has been fixed where the heap end in DSi mode would allow
      malloc() to allocate memory inside DTCM (which is used by the stack, and
      would corrupt it). Thanks to @ds-sloth for the initial report that
      resulted in finding the bug.

  - Other:

    - A new tutorial for BlocksDS has been started. It's available
      [here](https://blocksds.skylyrac.net/tutorial/), and the source code is
      available [here](https://github.com/blocksds/tutorial).

### Version 1.9.0 (2025-03-26)

- libnds:

  - Add initial helpers to load dynamic libraries with `dlfcn.h` functions. Note
    that this is still experimental. `dlopen()`, `dlsym()`, `dlerror()` and
    `dlclose()` are supported.
  - Fixed global C++ constructors that require libnds and the cothread scheduler
    to be initialized. Some functions previously called from the crt0 have been
    moved to `cothread_main()`, which runs after there is a valid multithreading
    environment.
  - Deallocate memory reserved for the FAT file system cache if `fatInit()`
    fails.
  - Extend `statvfs()` to return the `ST_RDONLY` flag for read-only media.
  - File system operations should now return `EROFS` for read-only DLDI
    drivers.
  - Made `libndsCrash()` public.
  - Fix potential issues involving FAT file system cache initialization.
  - Add some checks to libc system call functions like `open()`.

- DSWifi:

  - Fix `ioctl(FIONREAD, x)`, which used to return `EINVAL` even when it
    succeeded.
  - Remove Access Points from the list of availabled APs after enough time has
    passed without receiving any beacon packet from them. `Wifi_GetData()` and
    `Wifi_GetAPData()` have been updated to work with the changed system.
  - The array that specifies the order in which channels are scanned has been
    modified so that each channel is scanned the same number of times. This
    makes it easier to determine which APs to remove from the list of APs
    because we aren't prioritizing APs from any channel. Also, scan mode now
    always start with channel 1.
  - Old RSSI values of APs are now discarded instead of being used to average
    the value of the RSSI. This doesn't really affect how the values behave in
    real life that much, so this change saves memory with no noticeable change
    in the behaviour of the library.
  - Return error on timeouts when writing to baseband chip.
  - Add error checks when initializing RF chip.
  - Print debug message if the ARM7 TX queue is full when the library tries to
    add a new packet to it.
  - Some documentation improvements.

- dsltool:

  - Introduced tool to the repository. This tool is used to convert dynamic
    libraries in ELF format to DSL format, which is similar to ELF, but
    simplified. This DSL format can be loaded by libnds with `dlopen()`.

- teaktool:

  - Ensure that ELF files are loaded correctly instead of crashing if they
    aren't loaded and the pointer is NULL.
  - Fix format in a printf.

- SDK:

  - Documentation:

    - The new dynamic library system has been documented in the main
      documentation of BlocksDS.

  - Examples:

    - Three new examples have been added to show how to use the new dynamic
      library system.

  - crts:

    - Some initialization has been moved away from the crt0 of the ARM9 to
      libnds to fix global C++ constructors that require libnds and the cothread
      scheduler to be initialized.
    - A new linkerscript to build dynamic libraries has been added.

  - Other:

    - Libraries are now built with debug symbols (`-g`) to help debug
      applications made with them.

### Version 1.8.1 (2025-03-07)

- libnds:

  - Add a helper to convert UTF-16LE text (like the firmware player name and
    message) to UTF-8.
  - Modify `assert()` on the ARM7 to send the information to the ARM9 instead of
    displaying it on the no$gba console.
  - Added `swiIntrWaitAUX()` for the ARM7.
  - The Doxygen documentation of interrupt functions has been fixed.
  - The documentation of the firmware personal data has been improved with a
    warning saying that the struct may not be initialized right af the beginning
    of `main()` on the ARM9.
  - Always use `fake_heap_start` and `fake_heap_end` in `sbrk()`.
  - Some assertions in the timer functions were missing checks for values lower
    than zero, this has been fixed.
  - All instances of `sassert()` in common ARM7 and ARM9 code have been replaced
    by `assert()`.

- DSWifi:

  - Add player name information to beacon packets, and add it to the
    `Wifi_AccessPoint` struct so that clients can see it. This name can be
    replaced by any string defined by the developer if required.
  - Add way to get the RSSI of the AP we're connected to. It can be done by
    calling `Wifi_GetData(WIFIGETDATA_RSSI)`. @Snowshoe
  - Always include `ASSOCSTATUS_STRINGS` array in builds. It used to be removed
    in builds without sgIP.
  - Some minor documentation fixes.

- grit:

  - Update documentation (command line interface and changelog).
  - Let the build system define the version string compiled in the binary.

- SDK:

  - Examples:

    - In DSWifi examples, print multiplayer access points in color red when they
      aren't accepting new connections. Also, display the player name provided
      by the beacon frames.
    - There's a new test to verify that `sbrk()` works correctly in both the
      ARM7 and ARM9.
    - Update the asserts example to show that asserts that happen in the ARM7
      are sent to the ARM9 and displayed on the screen.

  - Documentation:

    - Document flag used for "twl" sections in ndstool and the linkerscripts.

  - Other:

    - Remove duplicated `__end__` entries in ARM7 linkerscript files.
    - The fake heap pointers are now setup on the ARM7, not only the ARM9.
    - The fake heap limit setup has been documented.
    - The R4RF DLDI driver included in the SDK has been updated.
    - Update CMake build system to link the debug version of libnds in debug
      builds.

### Version 1.8.0 (2025-02-28)

- libnds:

  - videoGL now tracks the number of textures using a palettes correctly.
    Previously, palettes would be deleted even when there were textures using
    them. @sillysagiri
  - `scanf()` has been fixed so that it doesn't record modifier keys on the
    output string.
  - Fix `readFirmware()` and `writeFirmware()` on the ARM9. They would silently
    fail when the source or destination buffer wasn't in main RAM (for example,
    when the buffer was in the stack in DTCM) because the ARM7 can't access
    other memory regions. Now, the functions will allocate temporary buffers to
    transfer data between the ARM7 and ARM9. Also, now they use a mutex so that
    they are thread-safe.
  - FatFs has been updated to version R0.15ap1.
  - The values used by `ledBlink()` have been documented as an enum.
  - There's a new define for the WiFi hardware in `REG_POWERCNT`.
  - There are new definitions for GRF files to specify background types.
  - `consoleVprintf()` is now exposed on the ARM7.
  - In the GRF struct there used to be a byte of padding in the struct that
    wasn't documented. It has now been explicitly documented as padding.
  - A helper has been added to check if a buffer is inside of main RAM.
  - Some unused internal FIFO command names have been removed.

- DSWifi:

  - Local multiplayer support has been added (NiFi). One DS acts as a
    multiplayer host (Access Point) and the other consoles connect to it.
  - The old operation mode has been renamed "Internet mode". It is possible to
    switch between Internet and local multiplayer modes depending on the needs
    of the application.
  - Scan mode now works differently. In Internet mode it shows all Access
    Points. In local multiplayer mode it only lists multiplayer hosts, in
    Internet mode the behaviour remains unchanged.
  - CMD/REPLY packet transmit support has been added to the library. This is a
    way to transfer data between a host and many clients more efficiently.
    However, regular data packets can still be sent between multiplayer clients
    and the host if the CMD/REPLY system isn't adequate for the application.
  - Beacon packet transmission is now properly supported and documented. The
    packets advertise the number of players currently connected to a host DS and
    whether the host accepts new connections or not. It also shows the game ID
    defined by the user, which is used to identify the right AP for a game.
  - When connecting to an Access Point, DSWifi is now honest about the transfer
    rates supported by the DS. If the AP rejects the connection, it will retry
    with all the rates defined in the IEEE 802.11b standard (even though only
    the first 2 out of the 4 are supported), which helps the AP accept the DS.
  - Many new multiplayer-related functions have been added to the library.
  - New documentation has been added, which explains how the library works
    internally, and how to use DSWifi in Internet and local multiplayer mode.
  - Huge refactor of ARM7 code and the corresponding ARM9 code that communicates
    with the ARM7. sgIP has been largely untouched. The code has been split into
    several files, and there is now a clearer split between sgIP and the rest of
    DSWifi.
  - The helper functions to read the firmware and to set the LED blink status
    have been removed. Now DSWifi calls the libnds functions instead.
  - Functions have been documented, IEEE 802.11 frame formats have been
    documented.
  - There are new defines for hardware registers based on GBATEK, and new
    defines for the fields in the hardware registers that are in used. The
    [melonDS forums](https://melonds.kuribo64.net/board/thread.php?id=34) have a
    lot of information (by @Arisotura) that has also been used as source when
    documenting register fields (like `W_RXFILTER` and `W_RXFILTER2`).
  - Debug messages have been added to the ARM7 code of the library. They are
    only available in debug builds.
  - WEP password usage has been documented. It wasn't clear how to use Hex/ASCII
    passwords.
  - Some unused fields of the `WifiData` struct have been removed.
  - Private definitions have been removed from public headers.

- grit:

  - Update GRF export code to use the new background type definitions proposed
    by @Garhoogin in [ptexconv](https://github.com/Garhoogin/ptexconv/issues/3).

- SDK

  - Examples:

    - New DSWifi examples have been added, including local multiplayer examples
      that show how to send CMD/REPLY packets and regular data frames of
      arbitrary sizes.
    - The WEP password input in the AP list example has been improved. The
      output of the example has also been improved.
    - The "get website" example now uses socket-related functions the way DSWifi
      expects them (`closesocket()` instead of `close()`).
    - The templates and examples now use the new LED defines.

  - Documentation:

    - The documentation of DSWifi now explains how to use the Internet and local
      multiplayer modes, as well as how the library works internally.
    - The licensing requirements of some libraries (picolibc, libstdc++) has
      been clarified by @asiekierka.

  - Other:

    - New debug ARM7 cores have been added. They use the debug versions of
      libnds and DSWifi.
    - The CMake build system now uses a linker group for the standard libraries
      to prevent linking errors due to circular dependencies. Also, banner title
      formation has been improved.

### Version 1.7.3 (2025-01-15)

- libnds:

  - Use custom version of `swiSoftReset()` instead of instruction `swi #0` to
    prevent crashes on DSi mode, where `swi #0` isn't implemented.
  - `swi*()` functions that don't actually use `swi` instructions (because of
    bugs in the implementation in the BIOS) have been documented.
  - `nitroFSInit()` now sets `errno` correctly if there is no NitroFS filesystem
    in the ROM.
  - The DSi mode checks of `soundExtSetFrequencyTWL()` have been moved out of
    `twl` sections so that this function can be safely called even in DS mode
    (even if it doesn't have any effect).
  - Calling `irqSet(flags, NULL)` or `irqSetAUX(flags, NULL)` is now safe.
    Previously, this would cause `NULL` to be used as interrupt handler instead
    of disabling the interrupt handler as expected.
  - The type `IntFn` has been deprecated in favour of `VoidFn`. Even the
    `interrupts.h` header didn't use `IntFn`, it was only used internally in
    `interrupts.c`.

- SDK:

  - Docker:

    - The Docker images are now built in a GitHub Actions pipeline in the SDK
      repository instead of locally in the computers of the developers.

  - Examples:

    - In the LibXM7 example that uses NitroFS, set pointer to `NULL` when it
      stops being used so that the program keeps track of whether songs are
      playing or not. This fixes a crash when trying to start a song after
      stopping a song.

  - Documentation:

    - Document the release process for new BlocksDS versions.
    - Document the existence minimal ARM7 core.
    - Remove references to scripts related to the release process used before
      using GitHub Actions.
    - Add link to `ndslib-archive` repository so that it can be used as
      reference to understand old NDS homebrew source code.
    - Clarify how to build examples in the setup instructions.

  - Other:

    - Use the right system header in `dldipatch` to fix a compiler warning.
    - PAlib is now available as a pacman package: `blocksds-palib`

### Version 1.7.2 (2025-01-07)

- libnds:

  - Fix compilation error due to incorrect names of slot-2 rumble functions.
  - Add debug assertions to check that `cothread_yield_irq()` is never called
    with interrupts disabled (when `IME` is 0).
  - Small optimization in `cothread_yield_irq()` wait loop on the ARM9.
  - Add helper constants for `swiUnpackBits()`.
  - Implement `getBatteryLevel()` on the ARM7 to mirror the ARM9 implementation.
  - Add function to check if FatFs cache has been initialized or not.
  - Fix code to read official cartridges from the ARM7. The previous code wasn't
    able to read data when the destination was in the stack (DTCM isn't visible
    by the ARM7).
  - Add error checks on the ARM7 to crash if DLDI is used before being setup.
  - Fix undefined C behaviour with some left shifts.
  - Add missing system include to ARM7 console header.

- SDK:

  - ARM7:

    - Restructure default ARM7 code to allow for multiple built-in ARM7 cores.
      Add `ARM7ELF` to the default makefiles to easily select the ARM7 core.
      Thanks, @GalaxyShard.

  - Documentation:

    - Document the new pre-built ARM7 cores.

  - Examples:

    - Use the new pre-built ARM7 core in LibXM7 examples instead of custom ARM7
      cores.
    - Update the BIOS bit unpack example to use the new constants introduced to
      libnds.

  - Other:

    - In the makefiles of DSWiFi, LibXM7 and Maxmod use `ar` from the ARM
      toolchain rather than the host to build the library.
    - Improve scripts to release new SDK versions.

### Version 1.7.1 (2024-12-25)

- libnds:

  - Fixed a bug where some assembly functions would be removed by the linker.
    This happened when a function is supposed to fall through the following one,
    but it is in a different section. If this other section isn't referenced
    anywhere, the linker would remove it.
  - A new system to send formatted text messages from the ARM7 to the ARM9 has
    been implemented. This works by using a ring buffer in main RAM that is
    allocated from the ARM9, so the user can adjust its size easily. This is
    still being tested and it may change.

- SDK:

  - Docker:

    - Install BlocksDS from pacman packages instead of building it from source.
      This will make it easier to install other third-party packages. It won't
      be needed to build them from source and install them, you will be able to
      simply install the package. The slim image only has the
      `blocksds-toolchain` package, the dev image has all the `blocksds-*`
      packages.

  - Documentation:

    - Update setup instructions.

  - Examples:

    - New example of how to use the ARM7 console to print text on the screen.

### Version 1.7.0 (2024-12-23)

- libnds:

  - An exception handler has been added to the ARM7. This one is a lot less
    useful than the ARM9 one because it's only called on undefined instructions
    and internal libnds errors.
  - Add `dldiRelocate()`, which allows relocating a DLDI driver to a different
    memory address.
  - Fix DLDI memory pointers not being relocated for non-BSS/noinit areas.
  - Update FatFs to R0.15a.
  - `glColorSubTableEXT()` now supports allocating empty palettes by passing a
    NULL pointer in the `table` argument. This is a small compatibility break
    because this used to free the palette. However, the old behaviour stays as
    long as `width` is 0. In most cases, `table` would be NULL and `width` would
    be 0, so this change is only a problem in unusual cases.
  - Disable MPU safely before calling the exit-to-loader ARM9 hook in case the
    hook doesn't do it properly.

- maxmod:

  - Remove non-standard `.struct` directives.

- SDK:

  - picolibc:

    - Add `asnprintf()` and `vasnprintf()`, matching newlib.
    - Fix memory leak in `asprintf()` and `vasprintf()`.

  - ndstool:

    - Add a default icon for new `.nds` files, preventing the generation of invalid
      banners.
    - Add support for extracting static `.nds` icons as `.bmp` files.
    - Allow specifying `-bt` without a language ID.
    - Fix the `-n` (latency) argument being a no-op, add corresponding `-n1` argument.
    - Fix the `-fh` (fix header CRC) command not working with TWL-enhanced `.nds` files.

  - Docker:

    - curl has been added to both the development and slim images.
    - Add new BlocksDS pacman repository during setup.

  - pacman:

    - The pacman server of BlocksDS is now independent from Wonderful Toolchain.

      - The repository with the package build files is now in the BlocksDS
        GitHub organization in this URL: https://github.com/blocksds/packages
      - BlocksDS still uses Wonderful Toolchain as source for the compiler and
        the standard C and C++ libraries. It will keep using wf-pacman for the
        forseeable future as well.
      - Special thanks to asie for all his help.
      - Updating old installations requires the user to run the following
        commands:

        ```bash
        wf-pacman -Sy wf-pacman
        wf-pacman -Syu
        wf-pacman -Syu
        ```

    - New libraries are now available as pacman packages (µLibrary, libwoopsi,
      dsmi) as well as the tool ptexconv.
    - The GitHub pipeline of the SDK repository has been removed and added to
      the packages repository.

  - Documentation:

    - Update documentation with the instructions to use the new pacman
      repository.
    - Some outdated licensing information has been updated.
    - The docs generation script has been split into a script that generates it
      and a script that pushes the built documentation to the repository.
    - The updating guide has been updated for versions between 1.3.0 and 1.7.0.

  - Examples:

    - New example of gesture recognition using the $N Multistroke Recognizer.
    - New example of how to use CMake to build a project with BlocksDS.
    - Update the exception handler example to also support triggering ARM7
      exceptions.

  - Other:

    - BlocksDS now has a dedicated URL (https://blocksds.skylyrac.net/) which
      means that it doesn't rely on GitHub URLs anymore. This main page
      redirects to the documentation, GitHub organization, and a NDS homebrew
      development manual.
    - A new prototype CMake build system has been added to the repository.
    - `CC` makefile variables have been renamed to `HOSTCC` when they refer to
      building host tools. This will make it possible to overwrite the host
      toolchain without also overwriting the ARM toolchain.
    - Use standard C types and fix includes in mkfatimg.
    - bin2c now has an option (`--noext`) that lets it export files excluding
      the extension from the name, the way some very old homebrew projects
      expect it.
    - Some sample defines have been added to the makefiles of the templates to
      clarify its syntax.

### Version 1.6.3 (2024-11-11)

- libnds:

  - Add compile-time warnings about unused result values to various library
    methods.
  - Ensure `nitroFSInit()` checks for successful FAT initialization.
  - Protect the alternate vector base region (`0x0000000` onwards)
    from writing and, if said base is not explicitly enabled, reading.
    This allows catching null pointer accesses at runtime as data aborts.

- SDK:

  - crt0:

    - Fix thread-local storage not being initialized properly during
      global constructor initialization.
    - Fix thread-local storage not being initialized at all on ARM7.

  - picolibc:

    - Add `memset_explicit()`.
    - Improve wctype compatibility.
    - Update ctype case conversion table to Unicode 15.1.0.

  - Toolchain:

    - Update binutils to 2.43.1.
    - The alternate `gold` linker is no longer shipped with the toolchain.

  - Other:

    - Add regression test for `setVectorBase()`.
    - Modify templates to use toolchain `gcc-ar` over host `ar` for
      packaging libraries; this ensures correct operation on systems
      without `binutils` installed, as well as when building libraries
      with link-time optimized objects.
    - Update ARM assembly code to always use UAL syntax.
    - Update official Docker image to Ubuntu 24.04.

### Version 1.6.2 (2024-11-04)

- libnds:

  - Filesystem:

    - Fixed a bug involving incorrect reads of recently written sectors.

- SDK:

  - Changes to examples:

    - Clean the 8-bit double-buffered bitmap example.

  - Other:

    - Improve FAQ and updating guide.

### Version 1.6.1 (2024-11-03)

- libnds:

  - Filesystem:

    - This version was supposed to include a fix for a bug involving incorrect
      reads of recently written sectors, but the submodule wasn't updated
      correctly so the fix was left out.

### Version 1.6.0 (2024-11-03)

- libnds:

  - Peripherals:

    - Add support for the "retail" (ATTiny-based) Motion Pack accelerometer
      to the DS Motion Card/Pak driver.
    - Clean up the DS Motion Card/Pak driver.
    - Fix the DS Motion Card driver not working on DSi consoles.
    - Fix the solar sensor not being detected on Boktai 1 cartridges.
    - Fix `peripheralSlot2SolarScanFast()` not working correctly.

  - GL2D:

    - Fix off-by-one errors when drawing textures with GL2D when the textures
      aren't flipped.
    - Reorganize GL2D setup code to reduce code duplication.

  - Other:

    - Fix return types and improve performance of integer square root helpers.
    - In `initSystem()`, fix video register clearing ranges and remove redundant
      VRAM configuration.
    - The GRF "HDR" RIFF chunk has been deprecated and it has been replaced by
      a new chunk called "HDRX", which is exactly the same, but it includes a
      version field so that it is future-proof.
    - Fix some issues that prevented LLVM from building the library. Add missing
      arguments to UDF instructions in the codebase. Add some explicit casts. Use
      `inttypes.h` definitions in `printf()` instead of explicit size modifiers.
    - Fix undefined behaviour warnings due to left shifts of signed integers.

- grit:

  - Update GRF export code to match the new format used by libnds.

- ndstool:

  - Use `git describe` output as version string instead of a hardcoded outdated
    version number.

- SDK:

  - crt0 and linker script files:

    - It is now possible to place DTCM variables and data at the end of DTCM
      instead of the beginning. This means the stack can grow downwards without
      affecting the variables at the beginning of DTCM. This is done by setting
      the value of the new symbol `__dtcm_data_size` to a non-zero value. The
      linker will helpfully point out if the data area is too small for a given
      program.
    - The user-configurable symbol `__shared_wram_size` has been added.
    - Assertions have been added to check that the user-defined sizes produce
      a valid executable.
    - Support for `.noinit` sections has been added.
    - Missing copyright notices have been added to linker scripts.
    - Minor cleanups and adjustments have been done to the crt0 code.

  - picolibc:

    - Add implementation of `<uchar.h>`.
    - Improve `powf()` accuracy.

  - Documentation:

     - Provide information about the build process of .nds files.
     - Add a FAQ to the documentation.
     - Add IRC channels to the support channels page.
     - Add notes about what to do after installing BlocksDS.
     - Credit all known contributors to all repositories of BlocksDS.

  - Examples:

    - Add NDS Motion card example.
    - Add example of scaling and rotating GL2D sprites.
    - Add `inttypes.h` include in some examples that require it after picolibc
      changes.

### Version 1.5.0 (2024-09-10)

- libnds:

  - Exception handling:

    - Add trivial crash handler to inform the user of unrecoverable error
      conditions, such as stack corruptions with stack smash protection
      enabled.
    - Add trivial release exception handler to inform the user of data aborts
      and other exception conditions even in release builds. This is enabled
      by default; this implementation omits stack and register dumps, making
      the `.nds` size increase negligible.
    - Tweak default exception handler to use a darker red for the background.

  - Filesystem:

    - Fix using Slot-2 direct access on `.nds` files over 32 MB. In particular,
      this fixes accessing large NitroFS filesystems under NO$GBA.

  - GRF loader:

    - Improve performance by using fast `memcpy()` over `swiCopy()`.
    - Rework loader to only read requested chunks from the filesystem,
      as opposed to reading all chunks and filtering them at a later stage.

  - Sound:

    - Add functions to play PSG, noise and sound samples on specific channels.
    - Add `soundCaptureStart` and `soundCaptureStop` high-level helpers for
      the sound capture functionality.

  - Other:

    - Add additional error checks to NitroFS and GRF functions.
    - Add unused result warnings to functions which can cause memory leaks if
      their result is not deallocated.
    - Document high-level DSi camera functions.
    - Fix console 'K' ANSI escape code not clearing characters on the line.
    - Fix includes for the latest picolibc commits.

- SDK:

  - New examples:

    - Add ANSI escape code tests.
    - Add sound capture example.

  - Changes to examples:

    - Add `.MOD` files to LibXM7 examples.
    - Add missing `fclose()` error checks.
    - Adjust examples using GRF files to showcase the loader's built-in
      asset decompression functionality.
    - Clean up camera and LibXM7 examples.

  - picolibc:

    - Add support for C11 Annex K functions (`_s`-suffixed functions).
    - Deprecate BSD-specific `<sys/tree.h>`.
    - Fix handling `NaN` in `scanf()` and `strtod()`.
    - Fix return values for `glob()`.
    - Fix the `FD_ZERO()` macro.
    - Initial support for POSIX.1-2024 in header files.
    - Other minor header file cleanups.
    - Replace `<_ansi.h>` with `<sys/cdefs.h>`.

  - Other:

    - Fix support for placing the Maxmod soundbank file in the NitroFS
      file system.
    - Make the SD card root directory configurable in default Makefile
      templates.
    - Remove Teak LLVM from the `-slim` Docker image. Most people don't need
      this toolchain, as it is in a highly experimental and unmaintained
      state; in addition, removing it from the image does not prevent people
      from installing it on top, but significantly reduces the download size
      for everyone else.
    - Remove usage of `__DATE__` in teaktool.

### Version 1.4.0 (2024-08-08)

- libnds:

  - Console:

    - Fix 'D' ANSI escape code, which was broken in version 1.3.1.
    - Document PrintConsole struct fields. Some of them are only meant to be
      used by libnds, which has been documented.
    - The size of some fields in the console struct has been reduced, and the
      fields have been reordered to reduce padding in the struct. Some fields
      were unused, and they have been removed.
    - Now it's possible to specify the 16-color palette to be used when loading
      custom fonts with their own palette.
    - `fontCharOffset` now works, which means that it is possible to specify
      that a font should be loaded after another font, so that two fonts can use
      the same tile block and save VRAM.
    - In order to be able to specify the palette and the `fontCharOffset`, a new
      function has been created: `consoleInitEx()`.
    - Mark the defaultConsole struct as const. It is needed to keep that data
      untouched because the user may initialize the default console several
      times in a program, and it's important to be able to return to the right
      initial state.
    - Some variables have been made private.
    - When a character outside of the character set of the font is printed, a
      space is now printed instead. Previously, it printed tiles outside of the
      font, which could result in garbage being printed on the screen.
    - New functions have been added to control the console without using awkward
      ANSI escape sequences: `consoleSetCursor()`, `consoleGetCursor()`,
      `consoleAddToCursor()` and `consoleSetColor()`.

  - Keyboard:

    - Make custom keyboards work. This seems to have never worked because libnds
      overwrote the custom keyboard struct with the default keyboard struct.
    - Keyboard struct fields have been refactored. Some field sizes are now
      smaller, some fields are now const. The order has been changed to reduce
      padding between fields and save even more RAM.
    - Ensure that the keyboard is always initialized to the right state with
      `keyboardShow()`. This lets you make a keyboard start in uppercase or
      lowercase state depending on your preferences.
    - Prevent keyboard functions from hanging if no keyboard is actually
      visible.

  - Other:

    - Fix crash when calling `peripheralSlot2InitDefault()` in a DSi retail
      unit. This didn't happen in DS, or in debugger DSi units.
    - Add helper to tell the GPU to apply fog to the clear buffer.
    - Flush RAM before copying console graphics to VRAM.
    - Implement `assert()` in the ARM9 and ARM7. In the ARM9 it works like
      `sassert()`, in the ARM7 it prints a no$gba debug message.
    - Clarify some comments about decompression routines of the BIOS.
    - Stop using ANSI escape sequences everywhere. Use direct console API
      functions instead, which are more self-explanatory.
    - The functions `sysGetCartOwner()` and `sysGetCardOwner()` have been added
      to be able to check the CPU owner of the Slot-1 and Slot-2 buses.
    - Add documentation to some functions without it, and fix some Doxygen
      comments.

- DSWiFi:

  - Stop generating `dswifi_version.h` as part of the build process.
  - Some warnings have been fixed.

- LibXM7:

  - Fix a crash when unloading MOD files.

- ndstool:

  - Fix NitroFS filesystem corruption when no banner is generated.

- grit:

  - Fix `libplum` build error with LLVM.

- mmutil:

  - Fix some incorrect types.

- SDK:

  - New examples:

    - Using fog in a 3D scene.
    - Sorting 3D translucent objects based on their distance to the camera and
      drawing them in the correct order.
    - How to use Maxmod song events.
    - How to stream a WAV file from the filesystem using Maxmod.
    - How to use the sound API of libnds to play PSG, noise and PCM audio.
    - How to use custom keyboards with libnds.

  - Changes to examples:

    - The basic Maxmod example now also shows how to play sound effects.
    - The example that loads custom fonts with the libnds console has been
      improved to load 2 fonts with custom 16-color graphics on one screen and
      one font with 256-color graphics on the other one.
    - Examples and test now don't use ANSI escape sequences. This makes the code
      a lot harder to understand.

  - Other:

    - Add page to the documentation about how to debug programs with libnds.
    - dlditool: Use `stdbool.h` instead of a custom boolean type.
    - Doxygen comments have been reorganized in all repositories so that they
      are uniform across all the codebase.
    - All Doxyfiles have been updated.

### Version 1.3.1 (2024-07-26)

- libnds:

  - Added memory barriers to libnds functions which remap user-accessible
    memory.
  - `consolePrintChar()` has been exposed in the public API. Coupled with
    internal refactors, this allows using the built-in console without
    pulling in printf/scanf as a dependency.
  - Fixed function parameters and improved parameters for BIOS RSA functions.
  - Fixed potential memory corruption when `micStopRecording()` was called
    twice.
  - Fixed regression in new touchscreen driver on CDC (TWL).
  - Improved documentation for the BIOS CRC-16 calculation function.
  - Minor optimizations to videoGL and console code.

- SDK:

  - New examples:

    - Added a 3D billboard drawing example.
    - Added a 3D spot lights example.
    - Added a 3D two-pass rendering example.
    - Added a BIOS bit unpacking example.
    - Added a BIOS CRC-16 calculation example.
    - Added a BIOS RSA decryption example.
    - Added a microphone recording example.
    - Added a Maxmod audio modes example.
    - Added a Maxmod reverb example.
    - Fixed a regression in the exception handler example.

  - picolibc:

    - The bundled version of picolibc has been updated.
    - Added an implementation of `posix_memalign()`.
    - Added support for `%a` and `%A` formats in `scanf()`.
    - Fixed `freopen()` not resetting the unget buffer.
    - Fixed hexadecimal string conversion in `strtod()`, `strtof()` and
      `strtold()`.
    - Fixed `lgammal()` corrupting the application-defined `signgam`
      value.
    - Fixed potential issue when calling `fclose()` more than once.
    - Fixed `printf()` rounding issues for `%a` and `%f` formats.
    - General header cleanups have been performed.

  - Other:

    - Expanded the touch input test to allow sampling input on initial pen
      press only, as opposed to every frame while the pen is touching the
      display.

### Version 1.3.0 (2024-07-06)

- libnds:

  - New touchscreen driver:

    - The touchscreen driver has been rewritten from the ground up.
    - A new routine for filtering measurements is now used for both TSC (NTR)
      and CDC (TWL) touch inputs. This should provide more accurate results,
      particularly on more worn down displays and screen protectors. More
      testing is required, however.
    - On TSC (NTR), `tscMeasure()` now uses the 16-clock-per-conversion method
      to speed up measurement readouts.
    - The duration of the critical (interrupt-blocking) section of the touch
      driver has been reduced, and the TSC (NTR) driver has had its performance
      optimized on top of that compared to 1.2.0 and below.
    - On the ARM7 side, `touchApplyCalibration` and `touchReadData` have been
      added to allow more granular access to the touchscreen driver's logic.
    - As these commands were only intended for TSC (NTR), `touchRead` and
      `touchReadTemperature` were moved to a new header, `tsc.h`, and renamed
      to `tscRead` and `tscReadTemperature` respectively.

  - Interrupt handling:

    - The interrupt dispatcher has been optimized to use `O(1)` as opposed
      to `O(n)` lookups. This is always faster on ARM9, and faster for
      more than 2-3 defined IRQ handlers on ARM7, which is the common
      scenario.
    - Fixed a bug where `irqClearAUX()` would disable the non-auxillary
      interrupt of the same bit mask on ARM7.
    - Fixed behaviour in setting and clearing of multiple interrupt
      handlers at a time (bit masks with more than one bit set). Now,
      setting multiple bits at once with `irqSet()` or `irqClear()` acts
      the same as setting one bit at a time.

  - Memory usage:

    - ITCM use has been reduced by about 320-380 bytes, depending on your
      codebase's use of libnds.
    - DTCM use has been reduced by 192 bytes - the size of the
      reserved section at the end of memory is now 64 bytes by default
      and can be controlled with the `__dtcm_reserved_size` linker
      symbol.
    - ARM7 IWRAM use has been reduced by 192 bytes - the size of the
      reserved section at the end of memory is now 64 bytes by default
      and can be controlled with the `__iwram_reserved_size` linker
      symbol.
    - The size of the supervisor and IRQ stack can now be controlled by
      defining the `__svc_stack_size` and `__irq_stack_size` linker
      symbols.

  - Graphics:

    - A new function has been added to set the object mode (regular, bitmap,
      window, blended): `oamSetBlendMode()`.
    - A new function has been added to get a SpriteSize entry from the size of a
      sprite in pixels: `oamDimensionsToSize()`. Also, `SpriteSize_Invalid` has
      been introduced to represent dimensions that aren't valid 2D sprite sizes.
    - New definitions have been added for the bit fields of the `BLDALPHA` and
      `BLDY` registers.
    - The following functions now return error codes: `glBindTexture()`,
      `glAssignColorTable()`, `glGetColorTableParameterEXT()`, and
      `glTexParameter()`, making it easier to handle errors gracefully when
      using them.
    - There has been a big refactor in videoGL to handle allocation errors
      gracefully (or at least crash with an assertion if the code can't recover
      from the error).

  - Code refactoring:

    - `RTC_CR`, `RTC_CR8` and `HALT_CR` have been renamed to `REG_RTCCNT`,
      `REG_RTCCNT8` and `REG_HALTCNT`, respectively.
    - GL2D now uses existing `videoGL.h` helpers instead of reimplementing
      its own copies.
    - Many fields and functions have been documented, including firmware
      flash commands, DLDI driver structures.
    - Missing `DMA_START` constants have been added.
    - The constants used in `tscReadTemperature` have been documented.
    - `SerialWaitBusy` has been renamed to `spiWaitBusy`.
    - `oamSetGfx()` has been moved away from the header to fix C++ builds.

  - Other:

    - ARM7 SPI bus helper functions have been added: `spiExchange`,
      `spiRead` and `spiWrite`.
    - `consoleLoadFont()` has been cleaned up. Note that the
      `convertSingleColor` option has been removed, as 1bpp fonts are now
      supported.
    - Decompression of Huffman-compressed data has been implemented.
      To faciliate this, `decompressStreamStruct()` has been added.
    - Decompression utility functions are now available in both the
      ARM9 and ARM7 build of libnds.
    - `glCallList()` and `cardStartTransfer()` now use the safe helper
      function `dmaSetParams()`.
    - wf-fatfs has been updated, bringing minor performance improvements
      to directory lookups.
    - The magic numbers used to represent MPU memory regions have been replaced
      by definitions.
    - A missing include has been added to `grf.h`.

- SDK:

  - New examples:

    - Added an 8-bit bitmap background loading example.
    - Added an example of combining 3D, 2D sprite, and 2D background display.
    - Added an example of loading sprites of all graphics types from GRF files.
    - Added an example of loading bitmap sprites.
    - Added an example of loading and using affine sprites.
    - Added examples of using regular windows and windows using objects as mask.
    - Added examples of using extended palettes for sprites and backgrounds.
    - Added an example of using a text console in an extended affine background.
    - Added an example of using the mosaic effect in sprites and backgrounds.
    - Added an example of animating 2D sprites by updating frames in real time
      or by pre-loading all frames to VRAM from the start.
    - Added an example of using 2D alpha blending and fade effects.
    - Added a BIOS decompression example.
    - Added a NitroFS paletted texture loading example.
    - Added a touch input test, and two examples.
    - Added an example of creating graphics effects using the horizontal
      blanking interrupt.
    - Added a sample minigame based on Space Invaders.

  - Changes to examples:

    - OAM memory and textures is now freed in all examples that allocate them.
      While this isn't needed in examples as short as ours, it's good practice
      to show developers how to free resources when they aren't needed anymore.
    - The names of the ROMs and the titles and subtitles in the ROM header have
      been modified to make them consistent across all examples.
    - Background IDs returned by `bgInit()` are now used instead of hardcoded
      layer numbers.
    - `videoSetMode()` is no longer used to enable sprites or to set sprite
      mapping modes, that should be done by the `libnds` sprite API.
    - Tilemaps are now explicitly excluded from grit generation in all the grit
      files that are used to convert sprites.

  - grit:

    - Fixed reading data from assembly files as input.
    - Fixed uninitialized memory use when loading a picture with an odd width.

  - picolibc:

    - The bundled version of picolibc has been updated.
    - Added an implementation of `funopen`.
    - Added bounds checking to `asctime_r` and `ctime_r`.
    - Added implementations of `fgetpos` and `fsetpos`.
    - Added stub implementations for POSIX unlocked file functions.
    - Fixed `fgetwc` and `fputwc` not setting the file stream to wide
      orientation.
    - Fixed `regex.h` not being usable when compiling C++ code.

  - Other:

    - Fixed NitroFS generation in the combined ARM7+ARM9 ROM template.
    - The BlocksDS SDK now depends on the `wf-nnpack` package, which provides
      standalone, command-line compressors for the decompression methods
      supported by the console's BIOS.
    - The code style of `libteak` and `DSWiFi` has been changed using
      `clang-format` to improve readability.
    - The documentation has been updated with additional notes about migrating
      from older and current versions of devkitARM, covering further potential
      issues.
    - The Teak LLVM toolchain is no longer mentioned in the Windows setup
      instructions, as it is not available there.

### Version 1.2.0 (2024-06-08)

- libnds:

  - videoGL:

    - Add `glGetColorTablePointer()` (returns pointer in VRAM to the palette
      of a texture).
    - Add `glGetTextureExtPointer()` (returns pointer in VRAM to the additional
      texture data of `GL_COMPRESSED` textures).
    - Fix allocation of `GL_COMPRESSED` textures when `VRAM_A` is not allocated
      to the 3D engine.
    - Fix crash in `glTexImage2D()` with no active texture.
    - Fix error checking in `glColorTableEXT()` and `glTexImage2D()`.
    - General code cleanup and improvements.
    - Minor optimization to loading `GL_RGB` textures using `glTexImage2D()`.
      Note that using this format is not recommended; see documentation for
      additional details.
    - `TEXTURE_SIZE_INVALID` has been added to GL_TEXTURE_SIZE_ENUM.
    - `glTexImage2D()` now fails correctly when invalid sizes are used.
    - Some minor comment improvements.

  - GL2D:

    - Improve error checking when loading textures.
    - Modify sprite sets to use `uint16_t` arrays for texture
      coordinates.

  - Other:

    - Add `hw_sqrtf()` - a hardware-accelerated alternative to `sqrtf()`.
    - Small optimizations to functions that use the hardware accelerators of
      division and square root.
    - Add support for detecting stack smash canaries.
      - As a result, the debug versions of libnds are now built with
        the stack protector enabled.
    - Add support for printing standard output to the debug console if
      the on-display console is not initialized.
    - Change `SOUND_FREQ` (ARM7) and `TIMER_FREQ` to always return the
      correct frequency value, rounded to the nearest achievable one.
      - This has been found in user research to be the most intuitive
        default; if you'd like alternate options, please let us know.
    - Fix `swiSwitchToGBAMode()`.
    - Improve documentation of RTC structs.

- SDK:

  - Add error code checks to 3D engine examples.
  - Add GL2D spriteset and tileset examples.
  - Add new tool: squeezer (by @huxingyi), used for generating packed textures
    for GL2D sprite sets. It has been forked to easily export formats used by
    GL2D instead of generic formats.
  - Add tests for `hw_sqrtf()`.
  - Avoid using `GL_RGB` and `TEXTURE_SIZE_n` defines in 3D engine examples.
  - Fix VRAM bank setup in "text over 3D" example.
  - Improve timer example.
  - Add a test for the videoGL functions that allocate textures and palettes.

### Version 1.1.0 (2024-05-08)

- libnds:

  - Add `keyboardExit()` function to deinitialize keyboard structures.
  - Add `realpath()` implementation.
  - Adjust `keyboardInit()` to only link the default keyboard if no custom
    keyboard is being used.
  - Fix `getcwd()` result when called in the root NitroFS directory.
  - Fix Slot-1 card reads not being aligned to 512 bytes.
  - Minor allocation/string handling bugfixes.
  - Fix some memory allocation issues found by GCC 14.

- SDK:

  - Add examples (paletted textures, rotation backgrounds, 16-bit backgrounds,
    sprites in sub screen, FAT file attributes, GL2D usage).
  - Add tests for `realpath()`.
  - Fix warnings found by GCC 14 in examples.

### Version 1.0.0 (2024-03-30)

- libnds:

  - Fix C++ builds (there was a missing cast from enum to int, and the Makefile
    was using the wrong program to link binaries).
  - Optimize some videoGL functions (compile them as ARM instead of Thumb to
    take advantage of the faster multiplication instructions).
  - Fix bug in `readdir()`.
  - Implement `__retarget_lock_*()` family of functions to allow libc functions
    to work in a multithreaded environment.
  - Make `glCallList()` take a `void` pointer instead of `u32`.
  - Add checks to NWRAM functions to see if MBK1-MBK5 are writable.
  - Don't remap NWRAM-A when starting the DSP (only B and C are needed).
  - Fix `swiUnpackBits()`.
  - Fix some casts to respect "const".
  - Fix some warnings.
  - Improve some documentation comments.
  - Deprecate typedef `fp` (the name is too short!) and `PUnpackStruct`.
  - Add missing files to the Doxygen documentation.

- SDK:

  - Add examples (3D object picking, 3D toon shading, building 3D display lists,
    3D volumetric shadows, compressed textures, orthogonal projections, using
    console windows with the default console API).
  - Improve C++ test to prevent regressions like during the last few versions.
  - Document memory map of the DS.
  - Add note about the Makefiles of BlocksDS not supporting paths outside of the
    root folder of the project (thanks, @lifehackerhansol).
  - Fix linking C++ projects in default makefiles.

- Maxmod:

  - Fix return type of `mmEffectCancel()` in ARM9 code.

### Version 0.14.0 (2024-03-02)

- libnds:

  - The GRF loading functions have been modified to be actually useful. In some
    cases it wasn't possible to infer the size of some data chunks of the file
    (it was impossible to calculate the size of a tileset, for example). The new
    functions break compatibility with the old ones, but this change was
    required.
  - Added `glTexSizeToEnum()` to convert sizes in pixels to `GL_TEX_SIZE_ENUM`
    values. Also, the funciton `glTexImage2D()` now accepts sizes in pixels as
    well as `GL_TEX_SIZE_ENUM` values.
  - Added a function to return the default drive (`sd:` in the case of DSi,
    `fat:` in the case of a DS).
  - FatFs has been moved to an external repository (wf-fatfs) which is included
    in libnds as a submodule. The documentation of FatFs has been removed from
    this repository.
  - Added some missing 3D polygon attribute definitions.
  - Fixed the return type of `swiSHA1Verify()`.
  - The `fatfs.h` header has been removed, it is redundant.

- SDK:

  - Refactor documentation.
    - It now uses Hugo, and it is available as a static website.
    - Some old sections have been updated.
    - The documentation of all libraries has been integrated with the
      documentation of BlocksDS so that everything is linked.
    - Document how to use Slot-2 flashcarts with BlocksDS applications.
    - Reword devkitARM porting guide.
    - A doxygen theme has been applied to the documentation of all the libraries
      used by BlocksDS.

  - Add lots of examples:
    - 3D and 2D graphics.
    - DSWifi.
    - How to use multiple DSP binaries in the same application
    - General NitroFS usage in an application (such as loading music for LibXM7
      or graphics to be used as 2D backgrounds or sprites).
    - DSi SHA1 functions.
    - Hardware timers.
    - Video capture (render to texture, dual screen 3D, save screenshot as PNG).
    - More text console examples.

  - Small change to makefiles that modifies the destination folder of build
    artifacts.

- LibXM7:

  - It now uses timer 0 instead of timer 1, so that Maxmod and LibXM7 use the
    same timer and it's easier to switch libraries.
  - The documentation has been improved.

- DSWifi:

   - WEP modes have been documented.
   - The prototypes of some functions have been cleaned up.
   - The documentation has been improved.

- Maxmod:

   - The return type of `mmEffectCancel()` has been fixed.
   - Some definitions have been turned into enums.
   - `inline` functions in headers have been turned into `static inline.`

### Version 0.13.0 (2024-02-01)

- libnds:

  - Breaking change: Refactor input handling in the ARM9. In order to fix a race
    condition where the touch screen state could be updated between calls to
    `scanKeys()` and `touchRead()` it has become mandatory to call
    `scanKeys()` before `touchRead()`, `keyboardGetChar()`,
    `keyboardUpdate()` and the deprecated `touchReadXY()`. Most programs
    are already doing this, but this may break a small number of programs that
    don't do it.
  - Implemented `isHwDebugger()`, which returns 1 if the console running the
    code is a hardware debugger, regardless of the DS model and CPU state. This
    is meant to replace `swiIsDebugger()`, which only works if the cache is
    disabled, and only in DS models (not DSi). The documentation of
    `swiIsDebugger()` has been updated to mention its limitations.
  - Fix Slot-2 tilt API introduced in version 0.11.0, which hadn't been tested
    on hardware. The old `peripheralSlot2TiltUpdate()` has been replaced by
    `peripheralSlot2TiltStart()` and `peripheralSlot2TiltRead()`.
  - Implemented `utime()` and `utimes()` for changing file modification
    dates.
  - Implemented `scandir()`, `alphasort()` and `versionsort()`,
  - Fixed `statvfs()` and `fstatvfs()` on NitroFS paths and files.
  - Added stubs for `getwd()` and `get_current_dir_name()`.
  - Added stubs for `getuid()`, `getgid()`, etc.
  - Add helpers to load GRF files generated by grit.
  - Reintroduce logic to read Slot-1 cartridges with card commands from the ARM7
    to save CPU cycles on the ARM9.
  - The value of the RAM size field in `REG_SCFG_EXT` in the ARM9 is now set
    to 16 MB or 32 MB instead of being fixed to 32 MB even in retail DSi units.
  - Some CP15 defines have been fixed.
  - Simplify logic in ARM7 input handler.
  - Generate default font from a PNG at build time instead of doing it from a
    preconverted BIN file to make it easier to replace it in the future.

- grit:

  - Added the `-D` argument, specifying the destination folder for
    non-shared data as a counterpart to `-O`.
  - Fixed a situation in which the first color in an image's palette would be
    used as transparent if the user-provided color (with `-gT`) was not
    present in the image.
  - Breaking change: Fixed GRF file output to properly follow the RIFF chunk
    format. It will also export new information in the file header, like using
    special magic values to specify the formats A3I5, A5I3 and TEX4x4, and
    specifying the number of colors contained in the palette (for 16-bit
    textures it's 0). In order for the new information to fit in the header,
    some fields have been increased in size.
  - Fixed palette size calculation for DS textures.
  - Improvements to error messages.

- LibXM7:

  - Make types `XM7_XMModuleHeader_Type` and `XM7_MODModuleHeader_Type`
    private. Developers consider their MOD/XM files as a typeless blob of data,
    they shouldn't need to cast it to anything, the library should do it itself.
  - The structs that define the MOD and XM formats have been made private, as
    well as some definitions internal to the player.
  - Some defines have been turned into enums, which will help developers and
    IDEs identify what to use in which functions.
  - The documentation has been updated.

- Tests:

  - Add test to read DSi SCFG registers to see which DSi features are available
    with the loader that has been used to launch the application.
  - Add test to display all configured MPU regions.

### Version 0.12.0 (2023-12-26)

- libnds:

  - Dot and dot-dot entries are now properly emitted in readdir(). In line
    with common software expectations, they mirror standard FAT filesystem
    behaviour, that is are present for all subdirectories. For NitroFS,
    these entries are emulated accordingly.
  - The `d_ino` field in `readdir()` output is now correctly populated, to
    match `stat()` and `fstat()`.
  - Added `nitroFSOpenById()` and `nitroFSFopenById()` functions, allowing
    opening files directly without paying the cost of a directory lookup.
  - Accordingly, NitroFS file systems which contain a FAT table but no FNT
    table can now be opened.
  - Optimized `glMaterialShinyness()`.

- SDK:

  - The default Makefiles have been simplified and now use compiler-provided
    `.specs` files. In turn, a few additional features have been added:
    - Support for picolibc's compiler define-based selection of the printf
      and scanf implementations.
    - The `__BLOCKSDS__` define, which can be used to detect a BlocksDS
      environment during building.
  - Fixed camera initialization with the default ARM7 binary.

- grit:

  - Added the `-ftB` argument, which outputs files with `.img`, `.map`,
    `.meta`, `.pal` extensions, as opposed to `.img.bin`, `.map.bin`,
    `.meta.bin` and `.pal.bin`.

### Version 0.11.3 (2023-12-04)

- libnds:

  - Added helpers to control microphone power independently from recording.
    This can be used for scenarios in which the DSP is tasked from recording
    microphone input.
  - Added helpers and definitions for the DSi GPIO registers.
  - Added function to detect availability of NWRAM.
  - Fixed `atexit()` handlers not being called during a normal `main()`
    return.
  - Fixed TSC configuration for enabling 47 kHz input/output in DSi mode.
  - Improved error handling in Teak DSP code execution helpers.
  - The Teak DSP is now powered off before loading a DSP binary.

- DSWiFi:

  - Reduced memory usage, especially while Wi-Fi is not initialized.

- ndstool:

  - Breaking: Instead of providing alternate-language banner text using
    `-bt5 "Text"`, the form `-bt 5 "Text"` is now required.
  - Added support for providing mutliple root directories for building NitroFS
    images. All specified root directories are combined to create the root of
    the file system.
  - Fixed `-w` treating other options as file masks.
  - Improved argument handling.

- SDK:

  - Updated compiler flags:
    - The superfluous `-mtune=arm7tdmi` has been removed from ARM7 Makefiles.
    - `-march=armv5te -mtune=arm946e-s` has been replaced with
      `-mcpu=arm946e-s+nofp` in ARM9 Makefiles.
    - `-Wl,--use-blx` has been added to ARM9 linker flags. This allows the
      use of the BLX opcode for linking ARM/Thumb code in place of trampolines,
      slightly improving final executable size and performance.

### Version 0.11.2 (2023-11-27)

- libnds:

  - Fixed a bug introduced in version 0.11.1 that didn't initialize audio
    hardware correctly in DSi mode.
  - Some superfluous audio helpers added in version 0.11.1 have been removed.
  - Move libteak to its own repository so that it can be reused by other
    toolchains.
  - Modify functions to load DSP binaries to return int instead of bool for more
    flexibility.

- DSP:

  - Move crt0 and linkerscript to libteak repository.
  - Preprocess all assembly files, not just the crt0.

### Version 0.11.1 (2023-11-25)

- libnds:

  - Fixed an edge case which could read to invalid small reads/writes to
    DSi/ARM7-controlled removable storage.
  - Added helpers to control `REG_SNDEXTCNT` from the ARM9 (to enable DSP
    audio output to the speakers, for example).
  - Some DSP functions have been moved to `twl` sections to save memory when
    the game runs in a regular DS.
  - Wrapped camera functions to prevent crashes when used in NDS mode.
  - Change license of DLDI-related files to Zlib with permission from the
    authors.
  - Fix Doxygen documentation of peripherals.

- DSP:

  - Added BTDMP helpers to stream audio from the DSP to the speakers. Added an
    example to show how to generate audio from the ARM7 and the DSP at the same
    time.
  - Added an example of how to use DMA to transfer data from the DSP memory to
    the ARM9 memory.

### Version 0.11.0 (2023-11-19)

- libc:

  - Fixed an important regression in `memcpy()` and `memset()` implementations.

- Improved file I/O performance:

  - Added support for batch reads and writes of contiguous clusters, improving
    SD card performance for very large sequential reads/writes.
  - Added `fatInitLookupCacheFile()`. This allows opting a file into having a
    special in-memory cache which significantly speeds up file seek operations.
  - Provisionally automatically enabled the in-memory cache for NitroFS files.
    If you're experiencing slowdowns, make sure to defragment your SD card -
    this requirement will be loosened in future releases (but it's still a good
    idea).
  - Integrated profi200's [dsi\_sdmmc](https://github.com/profi200/dsi_sdmmc)
    driver, improving reliability and performance for reading from and writing
    to the DSi's SD card.
  - Optimized unaligned buffer I/O performance for the DSi's SD card.
  - Only cluster table/directory-related reads will now be cached by the
    built-in sector cache. This allows better use of this sector cache; one can
    use `setvbuf()` to enable a larger cache for file I/O.
  - Other minor optimizations have been made throughout the code.

- Added a new Slot-2 API (`arm9/peripherals/slot2.h`).

  - Added support for detecting external RAM cartridges (SuperCard, M3, G6, DS
    Memory Expansion Pak, EZ-Flash variants, EverDrive).
  - Added support for enabling and disabling the data cache on the Slot-2 memory
    area. Combined with suitable bus speed detection for these cartridges, this
    allows efficient usage of such an external RAM area.
  - Added support for detecting and using the Gyro, Solar and Tilt sensors
    available on various GBA game cartridges.
  - Fixed detection of GBA cartridge rumble (WarioWare, Drill Dozer).
  - Modify rumble example to show how to use the new API.

- DLDI:

  - Moved the built-in sector cache into unused memory occupied by the reserved
    DLDI driver area. This effectly saves ~20KB of heap RAM for most homebrew.
  - The DLDI driver area size can now be changed by defining the `__dldi_size`
    symbol to a value away from the default of `16384`, such as `8192` (if
    your application is highly RAM-constrained - this may break support with
    some cartridges, however) or `32768` (restores compatibility with MoonShell
    versions at the cost of an additional 16KB of RAM).
  - The DLDI driver area is now guaranteed to be close to the beginning of the
    `.nds` file, which may slightly improve load times.

- DSP:

  - Add BTDMP and ICU helpers.
  - Refactor `crt0.s`.
  - Add examples of handling interrupts, including timer interrupts.

- libnds:

  - Rename some cache helpers for consistency.
  - Fixed a file handle leak that could occur if `nitroFSInit()` was pointed to
    an .nds file which does not contain a NitroFS file system.
  - Fixed a rare case in which `nitroFSInit()` could try reading from the GBA
    slot on the DSi, causing an exception.
  - Added `readFirmwareJEDEC()` function to read the ID of the DS firmware flash
    chip. (lifehackerhansol)
  - Minor optimizations have been done to `readUserSettings()`.
  - Fixed the `NDMA_DST_FIX` macro definition.

### Version 0.10.2 (2023-11-11)

- NitroFS: Fix file traversal not working without running a `chdir()` first.

### Version 0.10.1 (2023-11-11)

- Fix NitroFS directory reads occasionally failing on non-DLDI environments.

### Version 0.10.0 (2023-11-11)

- Build system:

  - The default makefiles no longer rely on the toolchain being in the current
    `PATH`. Now, the default Makefiles have the default path to Wonderful
    Toolchain, which can be overriden by the user if desired.
  - The makefiles used by the tests and examples have been moved to a system
    location so that they are more easily reused.
  - dldipatch has replaced dlditool as the default to apply DLDI patches, due to
    bugs in dlditool's patch application process:
    https://problemkaputt.de/gbatek-ds-cart-dldi-driver-guessed-address-adjustments.htm
  - Update your makefiles to take advantage of the updates.

- Filesystem improvements:

  - Replaced NitroFAT by a new Zlib-licensed implementation of the NitroFS
    filesystem by @asiekierka. This fixes the performance drawbacks of NitroFAT.
  - In `stat()` and `fstat()`, the fields `st_dev` and `st_ino` are now
    properly populated.
  - Fixed `stat()` not acknowledging `/` as a directory.
  - Remove NitroFAT support from ndstool.
  - The example makefiles have been modified to stop using mkfatimg.

- DSP:

  - Initial **experimental, incomplete** support for the Teak DSP of the DSi.
    This isn't ready to be used, it's still under development and it's going
    through a lot of changes. Most of the code is derived from @Gericom's
    prototype code.
  - Support for building DSP binaries won't be present on Windows until it's
    more stable. However, if you already have pre-built DSP binaries, it's
    possible to use them on Windows.
  - Introduced teaktool, which converts ELF files into TLF (Teak Loadable
    Format) files that can be loaded by libnds.
  - Added ARM9 functions to libnds to handle the DSP, load TLF files and
    communicate with programs running on the DSP.
  - Introduce libteak, a library with helpers to use the AHBM, DMA, APBP, ICU
    and timer peripherals. It has been documented and added to the Doxygen pages
    of libnds.
  - Added a few examples of how to use the currently supported DSP features.
  - Update user instructions and Dockerfile to use and mention the LLVM Teak
    toolchain.
  - Add NWRAM defintions and helpers.

- DLDI improvements:

  - The DLDI template now automatically calculates the "size" and "fix flags"
    fields of the header.
  - The binary R4 DLDI driver, used for DeSmuMe compatibility, has been replaced
    by a Zlib-licensed impementation built from source.

- libnds:

  - Microphone samples can now be captured using full 16-bit precision on DSi.
  - Cleaned up and added some missing MMIO/bitfield defines throughout libnds.
  - Implemented inlined BIOS calls based on gba-hpp. This should make code
    using BIOS calls slightly smaller and faster.
  - Small reorganization of syscalls code.
  - Slightly optimized coroutine threading code.
  - Added documentation about ARM7 audio helpers.

- Submodules:

  - Before this version, repositories owned by third parties were added as
    submodules to the SDK repository. This can be a problem if the owner isn't
    responsive, changes name, deletes the repository... In order to avoid
    issues, forks have been created under the BlocksDS organization. It is
    expected to contribute to the original repositories and update the fork to
    stay in sync. Contributing to the forks is a last resort option.

- Tests:

  - Added a new test for SWI functions.

### Version 0.9.1 (2023-10-19)

- Revert changes in Maxmod that duplicated some symbols.

### Version 0.9.0 (2023-10-18)

- SDK:

  - Native windows support added. Wonderful toolchains now distribute native
    Windows binaries, and the only required change in BlocksDS was to change a
    library used by Grit. Thank you, Generic and asie!
  - The stdio implementation of picolibc provided by Wonderful Toolchain has
    been patched by asie and this has substantially improved direct SD card read
    and write speeds.
  - The RTC interrupt is no longer used in any test, example or template. Users
    are now expected to timer interrupt instead because the RTC interrupt isn't
    supported on 3DS in DS/DSi mode or most emulators. Check the new code to see
    how to adapt old code. The RTC interrupt functions will still be supported
    to preserve compatibility with old projects that aren't updated.
  - Document the ARM9 <-> ARM7 boot synchronization routine.
  - In the dockerfile, set a locale to be able to pass UTF-8 characters to
    ndstool to appear in the title of the NDS ROM.
  - Add a test to ensure that the libnds modules that use the ARM9 <-> ARM7
    transfer memory region don't break.
  - New examples:
    - Getting key input state.
    - Using NitroFAT, DLDI and DSi SD in the same program.
    - Send a buffer in main RAM to the ARM7 from the ARM9.
    - Read battery status.
    - Set the real time clock of the NDS.

- libnds:

  - RTC:
    - Add new helpers to get and set the date. They use typedefs to move values
      between functions instead of byte arrays.
    - The old helpers that use byte arrays have been deprecated.
    - Using the RTC interrupt as a way to update the time every second has been
      deprecated.
  - Documentation:
    - Document values returned by the battery read function.
    - Document RTC helpers.
    - Add some ARM7 modules to the front page of the Doxygen documentation.
  - Memory:
    - Disable data cache and instruction fetch access to DTCM.
    - Rumble detection functions won't try to detect anything on DSi.
    - Change location of transfer region area on DSi so that it's uncached.
    - Import safe DMA helpers written by Gericom and use them from all DMA
      helpers.
  - Video:
    - Make `glGetInt()` wait for the GPU to be idle when getting the polygon
      and vertices count. It is common for developers to forget to wait.
    - Cleanup some helpers and add some missing VRAM definitions.
    - Document hardware bug of the DMA in GFX FIFO mode.
  - Other:
    - FatFs updated to R0.15p3.
    - Support the debug button (only available in emulators and debug consoles).
    - Switch to using ARM unified syntax (UAL).

- Grit:

  - Switch from libfreeimage to libplum. This allows us to build Grit on Windows
    easier.

### Version 0.8.1 (2023-08-01)

- libnds:

  - Fixed NitroFAT in emulators. It only worked when DLDI was initialized
    correctly, which isn't the case in emulators like no$gba.
  - Set the right CPU as owner of the Slot-1 bus in NitroFAT handling functions.

- SDK:

  - Updated build systems to generate Maxmod soundbanks in the NitroFAT
    filesystem if the filesystem is used. This isn't supported by ARM9 + ARM7
    makefiles for now, only by ARM9 makefiles.
  - Fixed segmentation fault in mkfatimg when not enough arguments are
    provided.
  - Stop relying on `make -j` in Makefiles. It is passed by make to any
    sub-make, so it isn't required.
  - Added basic Maxmod and Maxmod + NitroFAT examples.

### Version 0.8 (2023-07-16)

- libnds:

  - Filesystem:
    - `fatInit()` now correctly sets the current working directory.
    - NitroFAT now changes directory to `nitro:/` on initialization.
    - Fixed code that selects the default filesystem (DSi SD or DLDI).
  - Added asynchronous math functions to suplement the synchronous functions.
  - Added support for redirecting `stdout` and `stderr` to user functions.
  - Added support for more rumble packs.
  - Improved support for DSi regions in `guruMeditationDump()`.
  - Documented MPU setup code properly.
  - Cleaned up exception handling code.
  - Added missing `DLDI_SIZE_2KB` define.
  - Fixed leaking file handlers in `truncate()`.
  - Fixed memory leaks and handling in `image` and `pcx` modules.

- ndstool:

  - Fixed warnings.
  - Removed non-homebrew-related functionality.

- SDK:

  - Automatically link with libc and libstdc++ rather than forcing users to do
    it explicitly.
  - Support `*.arm.c` and `*.arm.cpp` filenames for compatibility with
    devkitARM-utilizing projects.
  - Fixed TLS initialization on the ARM7.
  - Improved bin2c.
  - Updated libc documentation.
  - Improved and cleanup some examples.

### Version 0.7 (2023-04-19)

- libnds:

  - Keyboard:
    - Fixed initialization glitch where it could blink for a frame.
    - Fixed backspace handling.
    - Added support for non-blocking keyboard capture when using cothreads.
  - cothread:
    - Fixed stack alignment.
    - Fixed the stack size of the scheduler thread.
  - Fixed no$gba debug messages on the ARM9.
  - Added support of no$gba debug messages to the ARM7.
  - Implemented `fatInit()`.
  - Improved `sassert()` so that it can exit to the loader instead of locking
    the application.
  - Unified all coding and documentation style of the codebase.
  - Changed license of GL2D to Zlib (with the author's permission).
  - Reduced the size of `OamState` structures.

- mmutil:

  - Fixed segfault with samples with implied zero loop.

- SDK:

  - Improved some old examples. Fix memory leaks in all examples that used
    `getcwd()`.
  - Fixed ARM9 linkerscript to place ITCM sections in ITCM correctly.
  - Added new examples: Exception handling, assertions, no$gba debug console.
  - Prevent mkfatimg from generating FAT images that are so small that FatFs
    can't mount them.
  - Improved installation instructions.

### Version 0.6 (2023-04-11)

- SDK:

  - Added a DLDI driver template.
  - Refactored `install` targets of the SDK components. Now, all components
    can be installed on their own, and they copy the licenses of the components
    to the installation directory.
  - Tweak bin2c behaviour to more closely match devkitPro's bin2s.
  - Use SPDX license identifiers in all libraries and components that end up in
    the NDS application binary.
  - Some cleanup of code formatting.

- **libnds**:

  - FIFO subsystem:
    - The FIFO subsystem has been cleaned up and documented.
    - Some bugs in the FIFO subsystem have been fixed (the stress test still
      fails, though).
    - Prevent using `cothread_yield()` in the ARM7.
  - Alignment of thread local storage sections has been fixed.
  - Added support for calling `stat()` on the root directory of a filesystem.
  - Added support for `statvfs()` and `fstatvfs()`.
  - Avoid pulling in the default keyboard data when stdin-requesting code is
    used. This saves over 10 KB of data in any situation where the default
    keyboard is not used (no keyboard or non-default keyboard alike).
  - Allow setting the duration of the lid sleep check, and to disable it
    completely.
  - Build release versions of the library as well as debug.
  - Document MPU setup steps and CP15 registers.
  - Enable more warnings in the Makefile and fix them.

- ndstool:

  - Support multiple languages in the banner.
  - Support more file formats for icons (GIF, PNG).
  - Support animated icons (from GIF files).

### Version 0.5 (2023-03-31)

- SDK:

  - Defined a default location for BlocksDS: `/opt/blocksds/`
  - LibXM7 has been integrated as a core library.
  - Use mkfatimg (distributed with FatFs) instead of `imgbuild.sh` to reduce
    the number of dependencies.
  - Fixed mmutil target in Makefiles in parallel builds.

- libnds:

  - Peripherals:
    - Improved rumble peripheral handling (including detection of the DS Rumble
      Pak).
    - Cleaned up `REG_EXMEMCNT` initialization for the Guitar Grip and Paddle
      peripheral drivers.
  - Improved error recovery in `glInit()`. This allows recovering the
    geometry engine from certain situations where a program exited in the
    middle of 3D engine processing.
  - Improved error recovery in `getcwd()`.
  - Fixed and simplified exit to loader code on the ARM7 side.
  - Improved documentation of exit to loader logic and `BoxTest()`.

### Version 0.4 (2023-03-26)

- SDK:

  - Use the Wonderful Toolchain to get full C++ standard library support.
    - As a result, BlocksDS now targets a specific version of binutils, gcc and
      picolibc.
    - Removed picolibc and avr-libstdcpp as submodules (all previous history has
      been condensed to one commit).
  - Simplified the build system of tests and examples.

- **libnds**:

  - Multithreading:
    - Added cooperative multithreading scheduler.
    - Enabled scheduler in the ARM9 by default.
    - Added examples of having multiple threads, mutexes, and asynchronous file
      loading.
    - Added support for thread-local storage.
    - Added mutexes to FIFO handling and removable storage accesses.
  - Added initial support and example of DSi camera (thanks, asie!).
  - Added support for `malloc()` on the ARM7.
  - Implemented stubs for `fchmod()`, `fchmodat()`, `fchown()`,
    `fchownat()`. `readlink()`, `symlink()`, `getentropy()`.
  - Updated FatFS to R0.15p2.
  - Fixed `glTexImage2D()` not flushing textures before copying them with DMA.

### Version 0.3.1 (2023-03-20)

- libnds:

  - Restored support of `gettimeofday()` on the ARM7.

### Version 0.3 (2023-03-20)

- SDK:

  - Added some tests.
  - Build system improvements (support two-line app titles, remove old makefiles).
  - libsysnds has been integrated in libnds.

- libnds:

  - Implemented a disk cache to improve FatFs performance.
  - Added support for handling DLDI in the ARM7, as opposed to only the ARM9.
    - This is currently controlled either using an additional, previously unused
      bit in the DLDI specification, or explicitly requested by the homebrew
      program.
  - Added function for the ARM9 to request the ARM7 to read the cartridge.
  - Added some missing definitions of DSi registers (SCFG/NDMA).
  - Improved TWL/DSi interrupt support.
  - Improved data cache handling for removable storage read/writes.
  - Fixed detecting certain types of 128 KB cart EEPROMs.
  - Fixed incorrect size detection for certain cases of cart EEPROM data.
  - Tweaked default keyboard texture to make the keycap legends opaque.
  - General cleanup of libnds code (like replacing magic numbers by defines).
  - Fixed `consoleDemoInit()` to restore display brightness when initializing.

### Version 0.2 (2023-03-15)

- SDK:

  - Improved C++ support (now the C++ standard library it is actually usable).
  - Improved C library support.
  - Fixed `install` target.

- libnds:

  - Integrated agbabi renamed as ndsabi. This provides fast implementations of
    `memcpy()`, `memmove()`, `memset()`, helper functions for facilitating
    coroutines, etc.
  - Implemented support for 1BPP fonts in `consoleLoadFont()` and replaced
    `default_font.bin` with a derivative of [Unscii](http://viznut.fi/unscii),
    limited to ASCII characters 32-127. In total, this saves ~7.25 KB of code
    size for any program using the built-in console.
  - Reduced the size of data structures controlling the built-in keyboard.
  - Implemented missing bounds checks in `keyboardGetKey()`.

### Version 0.1 (2023-03-14)

First beta release of BlocksDS. Features:

- SDK:

  - Supports libnds, Maxmod, DSWiFi.
  - Supports a lot of the standard C library.
  - Very early support of the standard C++ library.
  - Supports DLDI, DSi SD slot and NitroFAT (open source alternative of NitroFS)
    using Elm's FatFs.
  - Documentation on how to migrate projects to BlocksDS.
  - Docker image provided.

- libnds:

  - Added new CP15 control helpers for the ARM9.
  - Added Z1/Z2 read support for the TWL/DSi touch screen controller.
    This allows measuring an approximation of pressure, similar to NTR/NDS mode.

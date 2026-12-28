---
title: 'Updating guide'
weight: 9
---

Newer BlocksDS versions occasionally introduce breaking changes which require
developer action, as well as non-breaking changes which developers are encouraged
to implement. These are documented here.

Please refer to the [changelog](../../changelog) for a full list of changes,
including additions and enhancements to the SDK which are not listed here.

### Cloning old versions of the repository

During the migration to Codeberg the git submodule URLs have been updated to
point to the repositories in Codeberg using relative paths (so that future
migrations don't require more changes). However, older versions of the
repository still point to GitHub.

If you want to clone old versions of BlocksDS from Codeberg without using GitHub
for the submodules you will need to run the following two commands:

```sh
git config --global url.ssh://git@codeberg.org/blocksds/.insteadOf git@github.com:blocksds/
git config --global url.https://codeberg.org/blocksds/.insteadOf https://github.com/blocksds/
```

They will also set the URL of all submodules to their new URLs in Codeberg.

You can remove the configuration settings later if you want:

```sh
git config --global --unset url.ssh://git@codeberg.org/blocksds/.insteadOf
git config --global --unset url.https://codeberg.org/blocksds/.insteadOf
```

### Upgrading to BlocksDS 2.1.0

- Hardware timer 3 for the system counter of libnds and hardware timer 2 for
  system counter tasks. This is the case for both the ARM7 and the ARM9. They
  are required for things like mutexes with timeouts, `sleep()` and DSWiFi. If
  you don't use them, you don't need to make any changes to your code. If you
  use them, you'll need to use hardware timers 0 and 1 instead. If you need more
  hardware timers, consider using system counter tasks to replace what you were
  using some hardware timers for.

  This is needed because many libraries require to use timers, and currently
  there is no way to share them. Some ARM7 setups weren't even possible before
  (streaming audio with Maxmod + DSWiFi + `initClockIRQTimer()`).

- In the ARM7, call `systemCounterSetup()` after `irqInit()`. Also, switch to
  using `initClockIRQSystemTask()` instead of `initClockIRQTimer()`.

- In the ARM9, use `cothread_setup_time_slicing_system_counter()` instead of
  `cothread_setup_time_slicing()`.

- `comutex_acquire()` and `cosema_wait()` no longer enable IRQs in CPSR when
  they return, they preserve the state of CPSR instead.

### Upgrading to BlocksDS 2.0.2

- Resuming a thread after a yield no longer forcefully enables interupts in
  CPSR. Instead, it preserves the state that CPSR.I had when yield was called.

### Upgrading to BlocksDS 2.0.0

- Cooperative multithreading has turned into preemptive multithreading, and
  preemption can't be disabled because some libnds services now rely on it, like
  FIFO message handling. Single-threaded applications likely won't notice any
  change, but applications using cooperative multithreading will likely break if
  they are accessing shared resources that aren't fully protected by a mutex or
  a semaphore. Some parts of libnds are thread-safe (like filesystem access),
  but others aren't (like videoGL).

  There isn't a simple fix for this. The recommendation is to build your
  application with `-lnds9d` (and `-lnds7d` if you use a custom ARM7 core) to
  enable more error checks.

  Then, fix any thread that sets `REG_IME` to 0 or calls
  `enterCriticalSection()` without calling `leaveCriticalSection()` before
  yielding. If you really need to disable IRQs before yielding, use
  `cpsrDisableInterrupts()`, which disables interrupts by setting `CPSR.I` to 1.
  Note that `CPSR.I` is always set to 0 when resuming a thread.

  My recommendation is to add critical sections to most of your threads if you
  don't know which parts need to be protected. Then, reduce the scope of the
  critical sections once you have had time to analyze the code and understand
  which parts really need to be protected.

- DTCM static variables are now always stored on top of the user stack. This
  solves corruption bugs due to the stack growing into DTCM variables, but it
  also forces the build system to hardcode the total amount of DTCM reserved for
  static variables. The default is 4096 bytes, and part of that is used by
  libnds. If you get error `DTCM data overflow; increase __dtcm_data_size or
  move data out of DTCM`, you can fix it by adding the new size of the DTCM pool
  in your Makefile (in bytes):

  ```
  LDFLAGS := -Wl,--defsym,__dtcm_data_size=8192
  ```

- Stack management has changed. IRQs are now handled in undefined CPU mode
  instead of in the stack of the thread that was interrupted. The default IRQ
  stack size is now 512 bytes, and it can be changed by doing:

  ```
  LDFLAGS := -Wl,--defsym,__irq_user_stack_size=2048
  ```

  Debug builds of libnds (`-lnds9` and `-lnds7`) add canary values to the stack
  of all threads and the IRQ stack. If there's a stack overflow (or underflow)
  libnds will detect it and print an error message.

- FIFO user handlers and DSWiFi packet handlers now run from a thread instead of
  an IRQ handler. This shouldn't break anything (the handlers are generally
  small) but they can now be preempted, which could cause bugs. Disable
  interrupts in the handler if needed.

### Upgrading to BlocksDS 1.25.0

- In previous versions of Maxmod, in `mm_sound_effect`, fields `sample` and `id`
  were a union. Maxmod could determine if the user had writen `sample` or `id`
  because IDs are always below `0xFFFF`, and pointers to main RAM are always
  `0x2XXXXXX`. However, this isn't true in all platforms, so the two fields have
  been split, and it's necessary to manually set `sample` to `NULL` if you want
  `mmEffectEx()` to use the field `id` play a sample ID. If you allocate the
  struct in the stack you need to initialize it to known values. Also, be
  careful if you allocate it with `malloc()`. For example, if you're allocating
  the struct on the stack:

  ```c
  // Valid in C and C++
  mm_sound_effect effect =
  {
      .id = sample_ID,
      .rate = 1024,
      .handle = 0,
      .volume = 255,
      .panning = 128
      // sample is initialized to 0 implicitly
  };

  // Valid in C and C++ (remember to initialize all fields)
  mm_sound_effect effect;
  effect.id = sample_ID;
  effect.sample = NULL;
  effect.rate = 1024;
  effect.handle = 0;
  effect.volume = 255;
  effect.panning = 128;

  // Valid in C (not valid in C++)
  mm_sound_effect effect = { 0 }; // All fields are initialized to 0
  effect.id = sample_ID;
  effect.rate = 1024;
  effect.handle = 0;
  effect.volume = 255;
  effect.panning = 128;

  // Invalid
  mm_sound_effect effect; // Fields aren't initialized
  effect.id = sample_ID;
  effect.rate = 1024;
  effect.handle = 0;
  effect.volume = 255;
  effect.panning = 128;
  ```

### Upgrading to BlocksDS 1.22.3

- In previous versions, `__aeabi_read_tp()` showed an error message when it was
  used while the CPU is in IRQ mode, but only in debug builds. This could have
  caused hard-to-detect bugs in projects that never do a debug build, so the
  error message is now active always.

### Upgrading to BlocksDS 1.22.1

- When `read(stdin, ...)` is used to do a blocking read, it updates the keyboard
  automatically again. It can become very awkward to have a thread that calls
  `scanKeys()` that isn't the main thread.
- The ARM9+Teak default makefiles were still using the ARM7 core with WiFi
  support by default. Now, WiFi support has been removed to match the other
  makefiles. If needed, the ARM7 core with WiFi support can be selected in the
  user makefile.

### Upgrading to BlocksDS 1.22.0

- When `read(stdin, ...)` is used to do a blocking read, it no longer updates
  the keyboard automatically. Instead, the developer must have a different
  thread that updates the keyboard and calls `keyboardFifoPutc()` to add
  characters to the `stdin` FIFO. Also, the function no longer blocks or starts
  the keyboard if the FIFO has enough characters to fulfill the requested read.
  Instead, it only blocks if more characters have been requested than the ones
  that are available.
- The console buffer is no longer cleared on init unless it is also loading font
  graphics. We shouldn't assume that we know how to clear the console if we
  aren't loading graphics with a known format.

### Upgrading to BlocksDS 1.19.0

* When using section macros such as `ITCM_CODE`, `DTCM_BSS`, etc. you may now see a warning message akin to
  `ignoring attribute 'section (".itcm.text...")' because it conflicts with previous 'section (".itcm.text...")'`.
  This is caused by a change which places each section macro-annotated function and variable in an unique
  section for garbage collection purposes. You can fix this by either removing the duplicate macro from the declaration
  or making use of alternate `ITCM_FUNC(my_function)`, `DTCM_BSS_VAR(my_variable)`, etc. macros.

### Upgrading to BlocksDS 1.17.1

* Option `-nl` of `ndstool` has been renamed to `-pass`. The LoadMe DSi hybrid
  code has been fixed in no$gba, but not DeSmuME, so it is now disabled by
  default. If you were using `-nl` to fix the boot bug of version 1.17.0 you can
  remove this option from your build system.

### Upgrading to BlocksDS 1.17.0

* The DTCM memory region has been moved from `0x2FF0000` to `0x2FF4000`. This
  should only break code which writes [boot stubs](../../internal/exit_to_loader),
  in which case you can either use a DMA copy or
  [read from/write to a different memory mirror](https://codeberg.org/blocksds/libnds/pull/199).
* `ndstool` now creates LoadMe DSi hybrid images by default, but this creates
  NDS ROMs that don't work in no$gba and DeSmuME. You can pass `-nl` to
  `ndstool` to disable it and build correct NDS ROM images.

### Upgrading to BlocksDS 1.16.0

* `grit` used to silently fail if it was exporting a tiled map with too many
  tiles. The indices written to the file would be incorrect for the tiles that
  went over the limit. This error was quite hard to notice in some cases
  because some images have tiles that are very similar to others.

  Now it prints an error message (instead of silently failing or printing a
  warning) and fails the conversion. This may break the build process of some
  games, but it's important to check all images that fail to be converted
  because they weren't being converted correctly before.

  Some people abused `grit` in the past by passing images that had a big tileset
  on purpose. They would convert them as regular non-affine tiled backgrounds
  and disable tile flip bits so that the tile index would overflow into those
  two bits. The check wasn't active, so this would work. If you want to achieve
  the same effect, use options `-mB16:p4i12 -mRtp` to use a custom format
  without tile flip bits and to disable tileset optimizations based on tile
  flipping.

* The "size" field of `GRF` chunks in GRF files has been removed. This field was
  added in one of the initial versions of BlocksDS, and it makes it harder to
  support old and new files simultaneously. Programs using `grit`, `ptexconv`
  and the libnds helpers to load GRF files will need to rebuild all their
  graphics. Programs with custom parsers will need to modify their parsers to
  remove that field.

### Upgrading to BlocksDS 1.15.2

* The DSWiFi structs `Wifi_TxHeader` and `Wifi_RxHeader` are now private. They
  are never required by user code, and there is no equivalent in DSi mode, so
  it's better to hide them.

### Upgrading to BlocksDS 1.15.0

* The default makefiles of ARM9-only projects have switched to an ARM7 core that
  doesn't include DSWiFi because most projects don't need it, so it saves around
  40 KB of space in the NDS ROM of every other project.

  If you have copied the Makefile of the ARM9-only template to your own project,
  this doesn't affect you. It only affects you if you include the default
  makefile in your own makefile. In that case, you will need to add this line to
  go back to the previous core:

  ```
  ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_dswifi_maxmod.elf
  ```
* Field `rssi` of struct `Wifi_AccessPoint` is now signed instead of unsigned.
* Flag `WFLAG_APDATA_ADHOC` no longer works as ad hoc mode support has been
  removed (this is different from multiplayer mode, that's still supported).
  Field `macaddr` of struct `Wifi_AccessPoint` has been removed.
* Unused define `WFLAG_APDATA_SHORTPREAMBLE` has been removed.
* The strings of `ASSOCSTATUS_STRINGS` have been modified to make them useful.

### Upgrading to BlocksDS 1.14.2

* `ndstool` now handles DSi title IDs and units codes differently. This
  shouldn't affect any regular user of BlocksDS, but it may be a problem in some
  unusual cases.

  The new default title ID is `0x00030004`, not `0x00030000`. Also, with
  previous versions, title ID `0x00030000` would set the unit code to 2 and
  other title IDs would set the unit code to 3. This isn't automatic anymore.

  Some examples if you want to preserve the old behaviour:

  - `ndstool` with no `-u` becomes `ndstool -u 00030000`
  - `ndstool -u 00030004` becomes `ndstool -uc 3`
  - `ndstool -u 0003000F` becomes `ndstool -u 0003000F -uc 3`

### Upgrading to BlocksDS 1.14.0

* `WiFi_Deinit()`, introduced in version 1.13.1, no longer works after starting
  DSWiFi with Internet mode enabled. This is due to limitations of lwIP, which
  can't be deinitialized.
* Applications using DSWiFi to connect to the Internet will now need to replace
  all calls to `swiWaitForVBlank()` by `cothread_yield_irq(IRQ_VBLANK)`. Any
  infinite loop reading from sockets or writing to them needs to call
  `cothread_yield()` at some point to give lwIP the chance to process packets.
  The changes are required because DSWiFi now relies on the multithreading code
  of libnds to work.

### Upgrading to BlocksDS 1.13.1

* The function `Wifi_InitDefault()` of DSWiFi now takes an integer as an
  argument instead of a bool. The new values passed to the function have been
  designed so that old code still works.

### Upgrading to BlocksDS 1.8.0

* `ledBlink()` now takes an enum as an argument instead of an integer. In C++
   projects, this will cause an error until you add an explicit cast or you use
   one of the new defines.

### Upgrading to BlocksDS 1.7.0

* `glColorTableEXT()` now supports allocating empty palettes by passing a
  `NULL` pointer in the `table` argument. This is a small compatibility break
  because this used to free the palette. However, the old behaviour stays as
  long as `width` is 0. In most cases, `table` would be NULL and `width` would
  be 0, so this change is only a problem in unusual cases.
* Upgrading from previous installations of BlocksDS requires running the
  following commands:

  ```bash
  wf-pacman -Sy wf-pacman
  wf-pacman -Syu
  wf-pacman -Syu
  ```

### Upgrading to BlocksDS 1.6.0

* The GRF format has been slightly modified. This has been done to add a version
  field to the header. The GRF functions of libnds have been updated as well as
  grit, so you will have to rebuild your GRF files and update any GRF loader
  that you have implemented.

### Upgrading to BlocksDS 1.4.0

* Custom libnds keyboards now work. This seems to have never worked because
  libnds overwrote the custom keyboard struct with the default keyboard struct.
  Keyboard struct fields have been refactored. Some field sizes are now smaller,
  some fields are now const. The order has been changed to reduce padding
  between fields and save even more RAM. In order to see how to use custom
  keyboards, please, check the examples.
* Some fields of the `PrintConsole` have been modified to reduce the size of the
  struct. Please, check the examples to get more information.

### Upgrading to BlocksDS 1.3.0

* General changes:

  * The `ConsoleFont` struct no longer takes a `convertSingleColor`
    argument.

    * It is recommended to instead provide 1bpp font tile data, which
      will be automatically unpacked to use color indices 0 and 15.
      To generate a 1bpp font, you can use grit with the `-gB1` argument;
      see [default_font.grit](https://codeberg.org/blocksds/libnds/src/commit/f3b609b3099f256502cd241b8519ecc59e4f68a6/graphics/default_font.grit) for an example.
    * Alternatively, you can ensure that the font tiles use color indices
      0 and 15 (or 0 and 255 for 8bpp graphics) explicitly.

* ARM7-specific changes:

  * As these commands were only intended for TSC (NTR), `touchRead` and
    `touchReadTemperature` were moved to a new header, `tsc.h`, and renamed
    to `tscRead` and `tscReadTemperature` respectively.
  * In a similar fashion, `cdcTouchRead` is no longer available - it has
    been replaced by `cdcTouchReadData` which exposes all samples read;
    however, it is recommended to use `touchReadData` which supports both
    TSC (NTR) and CDC (TWL).
  * Some macro and function names have been changed:
    - `RTC_CR`, `RTC_CR8` and `HALT_CR` have been renamed to `REG_RTCCNT`,
      `REG_RTCCNT8` and `REG_HALTCNT`, respectively.
    - `SerialWaitBusy` has been renamed to `spiWaitBusy`.

### Upgrading to BlocksDS 1.2.0

* The `SOUND_FREQ` (ARM7) and `TIMER_FREQ` macros have been reworked to
  provide the nearest frequency to the one requested by the user, rounded.
  This changes their returned values in some cases; you may want to validate
  your uses of these macros.
* In `gl2d.h`, `glLoadSpriteSet` now expects an array of `uint16_t` integers
  for texture coordinates, rather than 32-bit `unsigned int`s. This has been done
  to reduce memory waste, as the coordinates always fit in a 16-bit integer.

### Upgrading to BlocksDS 1.0.0

* In `nds/bios.h`, the `PUnpackStruct` alias for `TUnpackStruct*` has been
  deprecated.
* In `nds/ndstypes.h`, the `fp` function pointer type has been deprecated.

### Upgrading to BlocksDS 0.14.0

* The `nds/arm9/grf.h` GRF file loading functions introduced in BlocksDS 0.13.0
  have been replaced.
* The `libxm7` library now uses timer 0, matching `maxmod`.

### Upgrading to BlocksDS 0.13.0

* Users are encouraged to use the new function `isHwDebugger()` over `swiIsDebugger()`
  to more accurately detect debug units.
* The GRF format used by Grit has been adjusted to properly follow the RIFF
  standard. As such, if your project relies on pre-generated GRF files, they may
  need to be regenerated.
* The Slot-2 tilt API introduced in BlocksDS 0.11.0 has been replaced.

#### libnds touch screen and keyboard handling

`scanKeys()` updates the internal state of the key handling code. This is then
used by `keysHeld()` and `keysDown()`.

However, BlocksDS also requires the user to call `scanKeys()` before any of the
following functions: `touchRead()`, `keyboardGetChar()`, `keyboardUpdate()` and
the deprecated `touchReadXY()`.

This is unlikely to be a problem in most projects, as the normal thing to do is
to both scan the keys and read the touchscreen status, not just read the
touchscreen.

The reason is that the functions `scanKeys()` and `touchRead()` aren't
synchronized in any way, which creates a race condition. Consider this code:

```c
while (1)
{
    scanKeys();
    if (keysHeld() & KEY_TOUCH)
    {
        touchPosition touchPos;
        touchRead(&touchPos);
        printf("%d, %d\n", touchPos.px, touchPos.py);
    }
    swiWaitForVBlank();
}
```

The state of the X and Y buttons, as well as the state of the touch screen, is
passed from the ARM7 with a FIFO message. This message can technically happen in
between `scanKeys()` and `touchRead()`, which means that it's possible that
`keysHeld() & KEY_TOUCH` is true, but the coordinates read by `touchRead()` are
(0, 0) because the user has stopped pressing the screen right at that point, and
`scanKeys()` read the outdated values while `touchRead()` read the updated
values.

In BlocksDS, `scanKeys()` is used to latch the current state of the keys and the
touch screen. This forces the developer to call `scanKeys()`, but it also
ensures that there are no race conditions, as `scanKeys()` will read all the
state atomically.

### Upgrading to BlocksDS 0.12.0

* In `readdir()`, `.` and `..` filesystem entries are now returned, both on
  FAT and NitroFS filesystems.

### Upgrading to BlocksDS 0.11.3

* If you were using the ndstool feature of adding alternate language banner text
  (added in BlocksDS 0.6), the argument syntax has changed from `-bt5 "Text"` to
  `-bt 5 "Text"`.

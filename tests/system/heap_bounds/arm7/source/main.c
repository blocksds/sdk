// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2025-2026

#include <stdbool.h>
#include <stdlib.h>

#include <nds.h>

bool malloc_test(void)
{
    // Wait until the ARM7 console is setup before printing to it
    while (!consoleIsSetup())
        swiWaitForVBlank();

    consolePuts("===== ARM7 =====\n");
    consolePuts("\n");

    consolePrintf("DSi mode: %d\n", isDSiMode());
    consolePrintf("Debugger unit: %d\n", isHwDebugger());

    consolePrintf("\n");

    consolePrintf("Heap\n");
    consolePrintf("\n");
    consolePrintf("Base: 0x%x\n", (unsigned int)getHeapStart());
    consolePrintf("End:  0x%x\n", (unsigned int)getHeapLimit());

    consolePrintf("\n");

    size_t heap_grow_size = getHeapLimit() - getHeapEnd();
    consolePrintf("Heap grow size: %u B\n", heap_grow_size);

    // Run some tests

    void *p;

    // This should succeed because we're allocating less space than available.
    p = malloc(heap_grow_size - (16 * 1024));
    {
        consolePrintf("malloc(max - 16 KB): 0x%x\n", (unsigned int)p);
        consolePrintf("Heap end: 0x%x\n", (unsigned int)getHeapEnd());

        if (p == NULL)
        {
            consolePrintf("Failed to allocate\n");
            return false;
        }
    }
    free(p);

    consolePrintf("\n");

    // Try to reserve more space than available
    p = malloc(heap_grow_size + (16 * 1024));
    {
        consolePrintf("malloc(max + 16 KB): 0x%x\n", (unsigned int)p);
        consolePrintf("Heap end: 0x%x\n", (unsigned int)getHeapEnd());

        if (p != NULL)
        {
            consolePrintf("malloc should have failed!\n");
            free(p);
            return false;
        }
    }

    consolePrintf("\n");

    return true;
}

void FIFO_UserValue32Handler(u32 value, void *userdata)
{
    bool ok = malloc_test();

    if (ok)
        consolePrintf("All tests passed!\n");
    else
        consolePrintf("Some tests failed!\n");

    consoleFlush();

    fifoSendValue32(FIFO_USER_01, ok);
}

// ------------------------------------------------------------------

volatile bool exit_loop = false;

void power_button_callback(void)
{
    exit_loop = true;
}

void vblank_handler(void)
{
    inputGetAndSend();
}

int main(int argc, char *argv[])
{
    // Initialize sound hardware
    enableSound();

    // Read user information from the firmware (name, birthday, etc)
    readUserSettings();

    // Stop LED blinking
    ledBlink(LED_ALWAYS_ON);

    // Using the calibration values read from the firmware with
    // readUserSettings(), calculate some internal values to convert raw
    // coordinates into screen coordinates.
    touchInit();

    irqInit();
    fifoInit();

    // Enable the system counter
    systemCounterSetup();

    installSoundFIFO();
    installSystemFIFO(); // Sleep mode, storage, firmware...

    // This sets a callback that is called when the power button in a DSi
    // console is pressed. It has no effect in a DS.
    setPowerButtonCB(power_button_callback);

    // Read current date from the RTC and setup a task to update the time
    // regularly. The task simply adds one second every time, it doesn't read
    // the date. Reading the RTC is very slow, so it's a bad idea to do it
    // frequently.
    initClockIRQSystemTask();

    // Now that the FIFO is setup we can start sending input data to the ARM9.
    irqSet(IRQ_VBLANK, vblank_handler);
    irqEnable(IRQ_VBLANK);

    // Setup the FIFO handler
    fifoSetValue32Handler(FIFO_USER_01, FIFO_UserValue32Handler, 0);

    while (!exit_loop)
    {
        const uint16_t key_mask = KEY_SELECT;
        uint16_t keys_pressed = ~REG_KEYINPUT;

        if ((keys_pressed & key_mask) == key_mask)
            exit_loop = true;

        swiWaitForVBlank();
    }

    return 0;
}

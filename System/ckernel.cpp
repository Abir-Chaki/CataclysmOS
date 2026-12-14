#include "io.h"
#include "console.h"
#include "pit.h"
#include "keyboard.h"
#include "shell.h"
#include "pmm.h"
#include "vmm.h"
#include "heap.h"

// Initialize static cursor coordinates
int Console::cursorX = 0;
int Console::cursorY = 0;
extern "C" void IDTInit();

extern "C" __attribute__((section(".text.startup"))) void SystemStartup() {
    __asm__ volatile("cli");
    IDTInit();
    PITInit(100);
    asm volatile("sti");

    // The color byte is an attribute (bg<<4 | fg). 0x00 is black-on-black, and the
    // hardware cursor is drawn in the FOREGROUND color of the cell it sits on,
    // so blank cells must have a non-black foreground or the cursor is invisible.
    Console::Clear(0x07);

    Console::Print("Initializing\n");
    Console::Print("[");
    for (int i = 0; i < 40; i++) {
        Console::Print("#");
        Sleep(50);
    }
    Console::Print("]\n");

    Console::Print("\n------- SYSTEM INFO -------\n");

    if (!PmmInit()) {
        Console::Print("PMM: init failed (no memory map?)\n");
        while (1) __asm__ volatile("cli; hlt");
    }
    Console::Print("PMM: ");
    ShellPrintDec(PmmFreeFrames() * 4);
    Console::Print(" KB free\n");

    if (!VmmInit()) {
        Console::Print("VMM: init failed\n");
        while (1) __asm__ volatile("cli; hlt");
    }
    Console::Print("VMM: paging enabled, free=");
    ShellPrintDec(PmmFreeFrames() * 4);
    Console::Print("K\n");

    if (!HeapInit()) {
        Console::Print("Heap: init failed\n");
        while (1) __asm__ volatile("cli; hlt");
    }
    struct Test { int x; Test(int v) : x(v) {} };
    Test* t = new Test(42);
    int* arr = new int[10];
    Console::Print("new: x="); ShellPrintDec(t->x);
    Console::Print("\n");
    delete t;
    delete[] arr;

    Console::Print("\n---------------------------\n");

    Console::Print("CataclysmOS - type 'help' for a list of commands.\n\n");
    Console::EnableCursor(14, 15);

    Shell shell;
    shell.Init();

    while (1) {
        // Drain everything the keyboard IRQ has queued, then sleep until the next interrupt.
        char c;
        while ((c = KeyboardGetChar()) != 0) {
            shell.HandleChar(c);
        }
        __asm__ volatile("hlt");
    }
}
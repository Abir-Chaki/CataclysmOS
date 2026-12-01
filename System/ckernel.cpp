#include "io.h"
#include "console.h"
#include "pit.h"

// Initialize static cursor coordinates
int Console::cursorX = 0;
int Console::cursorY = 0;
extern "C" void IDTInit();

extern "C" __attribute__((section(".text.startup"))) void SystemStartup() {
    __asm__ volatile("cli");
    IDTInit();
    PITInit(100);
    asm volatile("sti");
    
    Console::Clear(0x07); // Black background

    Console::Print("Welcome to CataclysmOS!\n");
    
    Console::Print("A:/System> ");
    //asm volatile("int $6");
    Console::EnableCursor(14,15);

    while (1) {
        __asm__ volatile("hlt");
    }
}